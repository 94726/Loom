/* Copyright (c) Meta Platforms, Inc. and affiliates. */

// A library written only against react/loom/LoomApi.h, run through a renderer: what its props expand to lays out in
// the same commit, its callbacks see the commit pipeline, and its layouts and native nodes mount.

#include "../../../loom/Loom.h"

#include <gtest/gtest.h>

#include <map>

#include "../core/LoomLibraries.h"
#include "../core/LoomRenderer.h"

namespace facebook::react {
namespace {

struct Frame {
  float x{0};
  float y{0};
  float width{-1};
  float height{-1};
};

class LibraryRenderer {
 public:
  LibraryRenderer() {
    LoomRenderer::NativeOperations operations;
    operations.applyBatch = [this](SurfaceId, LoomMountBatch batch) {
      for (const auto& operation : batch.operations) {
        if (const auto* layout = std::get_if<DirectLayoutOperation>(&operation)) {
          frames[layout->tag] = Frame{layout->x, layout->y, layout->width, layout->height};
        } else if (const auto* insert = std::get_if<DirectInsertOperation>(&operation); insert && insert->hasLayout) {
          frames[insert->tag] = Frame{insert->x, insert->y, insert->width, insert->height};
        } else if (const auto* create = std::get_if<DirectCreateOperation>(&operation)) {
          created.push_back(create->tag);
        }
      }
    };
    operations.registerEventTarget = [](SurfaceId, Tag, InstanceHandle::Shared) {};
    operations.unregisterEventTarget = [](SurfaceId, Tag) {};
    renderer = std::make_unique<LoomRenderer>(1, std::move(operations));
    renderer->setConstraints(200, 200, 200, 200);
    renderer->createNode(1, "Root", folly::dynamic::object());
    renderer->completeRoot(1, {});
  }

  void create(folly::dynamic props) {
    props["collapsable"] = false;
    renderer->createNode(2, "RCTView", std::move(props));
    renderer->completeRoot(1, {2});
  }
  void update(folly::dynamic props) {
    renderer->cloneNodeWithNewProps(2, props);
    renderer->completeRoot(1, {2});
  }
  Frame frame(Tag tag = 2) const {
    const auto found = frames.find(tag);
    return found != frames.end() ? found->second : Frame{};
  }

  std::map<Tag, Frame> frames;
  std::vector<Tag> created;
  std::unique_ptr<LoomRenderer> renderer;
};

class LoomLibrariesTest : public ::testing::Test {
 protected:
  void SetUp() override {
    LoomLibraries::reset();
  }
  void TearDown() override {
    LoomLibraries::reset();
  }
};

/** A surface the way the binding makes it: work submitted to its commit thread runs at once. */
std::shared_ptr<LoomLibrarySurface> makeSurface(LibraryRenderer& view) {
  auto surface = std::make_shared<LoomLibrarySurface>();
  surface->surface = 1;
  surface->submit = [](std::function<void()> work) { work(); };
  LoomLibraries::attach(*surface, *view.renderer);
  return surface;
}

/** A square: the prop's number is its side. */
void defineBox(loom::Precedence precedence = loom::Precedence::Below) {
  const auto error = loom::define("test.box", [precedence](loom::Api& api) {
    api.defineProp("extBox").layout().precedence(precedence).expand(
        [](const loom::PropValue& side, const loom::Environment&, loom::ExpandedProps& emit) {
          if (side.isNumber()) {
            emit.set(loom::Key::Width, side.asNumber());
            emit.set(loom::Key::Height, side.asNumber());
          }
        });
  });
  ASSERT_EQ(error, "");
}

TEST_F(LoomLibrariesTest, AnExpandedPropLaysOutInTheCommitThatSetsIt) {
  defineBox();
  LibraryRenderer view;
  view.create(folly::dynamic::object("extBox", 40));
  EXPECT_EQ(view.frame().width, 40);
  EXPECT_EQ(view.frame().height, 40);
}

TEST_F(LoomLibrariesTest, ChangingTheValueChangesWhatItEmitted) {
  defineBox();
  LibraryRenderer view;
  view.create(folly::dynamic::object("extBox", 40));
  view.update(folly::dynamic::object("extBox", 60));
  EXPECT_EQ(view.frame().width, 60);
  EXPECT_EQ(view.frame().height, 60);
}

TEST_F(LoomLibrariesTest, RemovingThePropResetsWhatItEmitted) {
  defineBox();
  LibraryRenderer view;
  view.create(folly::dynamic::object("extBox", 40));
  view.update(folly::dynamic::object("extBox", nullptr));
  EXPECT_EQ(view.frame().width, 200); // auto again: it stretches across its parent
  EXPECT_EQ(view.frame().height, 0);
}

TEST_F(LoomLibrariesTest, TheElementsOwnPropsWinBelow) {
  defineBox();
  LibraryRenderer view;
  view.create(folly::dynamic::object("extBox", 40)("width", 90));
  EXPECT_EQ(view.frame().width, 90);
  EXPECT_EQ(view.frame().height, 40);
}

TEST_F(LoomLibrariesTest, AboveWinsOverTheElementsOwnProps) {
  defineBox(loom::Precedence::Above);
  LibraryRenderer view;
  view.create(folly::dynamic::object("extBox", 40)("width", 90));
  EXPECT_EQ(view.frame().width, 40);
  view.update(folly::dynamic::object("width", 70));
  EXPECT_EQ(view.frame().width, 40);
}

TEST_F(LoomLibrariesTest, AnElementThatSetsAnEmittedKeyOwnsItFromThenOn) {
  defineBox();
  LibraryRenderer view;
  view.create(folly::dynamic::object("extBox", 40));
  view.update(folly::dynamic::object("width", 90));
  EXPECT_EQ(view.frame().width, 90);
  view.update(folly::dynamic::object("extBox", 50));
  EXPECT_EQ(view.frame().width, 90);
  EXPECT_EQ(view.frame().height, 50);
}

TEST_F(LoomLibrariesTest, OnChangeSeesTheLifeOfAProp) {
  std::vector<std::string> events;
  const auto error = loom::define("test.hooks", [&events](loom::Api& api) {
    api.defineProp("extWatched")
        .onChange([&events](const loom::NodeRef& node, const loom::PropValue& from, const loom::PropValue& to) {
          events.push_back(
              std::to_string(node.tag) + " " + (from.isNull() ? "-" : std::to_string(int(from.asNumber()))) + " " +
              (to.isNull() ? "-" : std::to_string(int(to.asNumber()))));
        });
  });
  ASSERT_EQ(error, "");
  LibraryRenderer view;
  view.create(folly::dynamic::object("extWatched", 1));
  view.update(folly::dynamic::object("extWatched", 2));
  view.update(folly::dynamic::object("extWatched", 2));
  view.update(folly::dynamic::object("extWatched", nullptr));
  EXPECT_EQ(events, (std::vector<std::string>{"2 - 1", "2 1 2", "2 2 -"}));
}

TEST_F(LoomLibrariesTest, ADeletedNodeEndsItsProps) {
  std::vector<std::string> events;
  ASSERT_EQ(
      loom::define(
          "test.deleted",
          [&events](loom::Api& api) {
            api.defineProp("extDeleted").onChange([&events](const loom::NodeRef&, const loom::PropValue&, const loom::PropValue& to) {
              events.push_back(to.isNull() ? "end" : "start");
            });
          }),
      "");
  LibraryRenderer view;
  view.create(folly::dynamic::object("extDeleted", 1));
  view.renderer->completeRoot(1, {});
  EXPECT_EQ(events, (std::vector<std::string>{"start", "end"}));
}

TEST_F(LoomLibrariesTest, APropsFlagsTellLoomWhatItDoes) {
  ASSERT_EQ(
      loom::define(
          "test.flags",
          [](loom::Api& api) {
            api.defineProp("extGlow").repaintOnly().needsNativeView(false);
            api.defineProp("extGap").layout();
          }),
      "");
  const auto glow = loom::PropKeys::idOf("extGlow");
  const auto gap = loom::PropKeys::idOf("extGap");
  EXPECT_TRUE(loom::PropKeys::isRepaintOnly(glow));
  EXPECT_TRUE(LoomPropKeys::has(glow, kLoomKeyPaintWithoutView));
  EXPECT_FALSE(loom::PropKeys::affectsLayout(glow));
  EXPECT_TRUE(loom::PropKeys::affectsLayout(gap));
}

TEST_F(LoomLibrariesTest, AValueTypeParsesWhatJavaScriptSetAndInterpolates) {
  ASSERT_EQ(
      loom::define(
          "test.types",
          [](loom::Api& api) {
            loom::ValueType size;
            size.parse = [](const loom::PropValue& raw) -> std::optional<loom::PropValue> {
              if (raw.isString()) {
                return raw.asString() == "big" ? loom::PropValue(80.0) : loom::PropValue(20.0);
              }
              return raw.isNumber() ? std::optional<loom::PropValue>(raw) : std::nullopt;
            };
            size.interpolate = [](const loom::PropValue& from, const loom::PropValue& to, double t) {
              return loom::PropValue(from.asNumber() + (to.asNumber() - from.asNumber()) * t);
            };
            api.defineProp("extSize").layout().valueType(size).expand(
                [](const loom::PropValue& value, const loom::Environment&, loom::ExpandedProps& emit) {
                  emit.set(loom::Key::Width, value);
                });
          }),
      "");
  LibraryRenderer view;
  view.create(folly::dynamic::object("extSize", "big"));
  EXPECT_EQ(view.frame().width, 80);
  view.update(folly::dynamic::object("extSize", "small"));
  EXPECT_EQ(view.frame().width, 20);
  const auto mid = loom::ValueTypes::interpolate(loom::PropKeys::idOf("extSize"), 20.0, 80.0, 0.5);
  ASSERT_TRUE(mid.has_value());
  EXPECT_EQ(mid->asNumber(), 50);
  EXPECT_FALSE(loom::ValueTypes::encode(loom::PropKeys::idOf("extSize"), 20.0).has_value());
}

TEST_F(LoomLibrariesTest, AChannelHandlerReadsAndChangesTheTree) {
  std::string component;
  std::vector<Tag> children;
  std::optional<loom::LayoutSize> before;
  ASSERT_EQ(
      loom::define(
          "test.channel",
          [&](loom::Api& api) {
            api.defineChannel("test.resize", [&](loom::NodeTree& tree, const loom::ChannelMessage& message) {
              component = tree.componentNameOf(message.tag).value_or("");
              children = tree.childrenOf(tree.rootTag());
              before = tree.layoutSizeOf(message.tag);
              loom::Props patch;
              patch.set(loom::Key::Width, message.words.at(0));
              tree.updateProps(message.tag, patch);
              tree.applyChanges();
            });
          }),
      "");
  LibraryRenderer view;
  view.create(folly::dynamic::object("width", 40)("height", 10));
  auto surface = makeSurface(view);
  const auto channel = LoomLibraries::channelIndex("test.resize");
  ASSERT_GE(channel, 0);
  loom::ChannelMessage message;
  message.tag = 2;
  message.words = {75};
  LoomLibraries::deliver(channel, *surface, *view.renderer, message);
  EXPECT_EQ(component, "RCTView");
  EXPECT_EQ(children, std::vector<Tag>{2});
  ASSERT_TRUE(before.has_value());
  EXPECT_EQ(before->width, 40);
  EXPECT_EQ(view.frame().width, 75);
}

TEST_F(LoomLibrariesTest, ATreeLaysOutASubtreeOnItsOwn) {
  std::optional<loom::LayoutSize> size;
  std::optional<loom::LayoutSize> bounded;
  ASSERT_EQ(
      loom::define(
          "test.subtree",
          [&](loom::Api& api) {
            api.defineChannel("test.measure", [&](loom::NodeTree& tree, const loom::ChannelMessage& message) {
              size = tree.measureSubtree(message.tag, 120, false);
              bounded = tree.measure(message.tag, loom::Constraints{0, 50, 0, 100});
            });
          }),
      "");
  LibraryRenderer view;
  view.create(folly::dynamic::object("height", 30));
  auto surface = makeSurface(view);
  loom::ChannelMessage message;
  message.tag = 2;
  LoomLibraries::deliver(LoomLibraries::channelIndex("test.measure"), *surface, *view.renderer, message);
  ASSERT_TRUE(size.has_value());
  EXPECT_EQ(size->width, 120);
  EXPECT_EQ(size->height, 30);
  ASSERT_TRUE(bounded.has_value());
  EXPECT_EQ(bounded->height, 30);
}

TEST_F(LoomLibrariesTest, SurfaceStateIsKeptAndAPosterComesBackToTheCommitThread) {
  int total = 0;
  loom::CommitPoster poster;
  ASSERT_EQ(
      loom::define(
          "test.state",
          [&](loom::Api& api) {
            api.defineChannel("test.count", [&](loom::NodeTree& tree, const loom::ChannelMessage& message) {
              tree.surfaceState<int>("count") += static_cast<int>(message.words.at(0));
              total = tree.surfaceState<int>("count");
              poster = tree.poster();
            });
          }),
      "");
  LibraryRenderer view;
  auto surface = makeSurface(view);
  const auto channel = LoomLibraries::channelIndex("test.count");
  loom::ChannelMessage message;
  message.words = {2};
  LoomLibraries::deliver(channel, *surface, *view.renderer, message);
  LoomLibraries::deliver(channel, *surface, *view.renderer, message);
  EXPECT_EQ(total, 4);
  int later = 0;
  poster([&later](loom::NodeTree& tree) { later = tree.surfaceState<int>("count"); });
  EXPECT_EQ(later, 4);
  surface.reset();
  later = -1;
  poster([&later](loom::NodeTree&) { later = 0; });
  EXPECT_EQ(later, -1); // the surface is gone: nothing runs
}

TEST_F(LoomLibrariesTest, CommitPhasesSeeWhatTheirFilterMatches) {
  std::vector<std::string> seen;
  ASSERT_EQ(
      loom::define(
          "test.phases",
          [&](loom::Api& api) {
            api.defineProp("extTracked");
            api.onCommit(loom::CommitPhase::SurfaceStarted, [&](loom::NodeTree&, const loom::ChangeSet&) {
              seen.push_back("started");
            });
            api.onCommit(
                loom::CommitPhase::LayoutDone,
                loom::CommitFilter{{}, {"extTracked"}, {}},
                [&](loom::NodeTree&, const loom::ChangeSet& changes) {
                  for (const auto tag : changes.created) {
                    seen.push_back("created " + std::to_string(tag));
                  }
                  for (const auto& node : changes.updated) {
                    seen.push_back("updated " + std::to_string(node.tag));
                  }
                });
            api.onCommit(loom::CommitPhase::NodesDeleted, [&](loom::NodeTree&, const loom::ChangeSet& changes) {
              for (const auto tag : changes.deleted) {
                seen.push_back("deleted " + std::to_string(tag));
              }
            });
            api.onCommit(loom::CommitPhase::SurfaceStopped, [&](loom::NodeTree&, const loom::ChangeSet&) {
              seen.push_back("stopped");
            });
          }),
      "");
  LibraryRenderer view;
  auto surface = makeSurface(view);
  view.create(folly::dynamic::object("width", 10)("extTracked", 1));
  view.update(folly::dynamic::object("width", 20)); // the filter's key did not change
  view.update(folly::dynamic::object("extTracked", 2));
  view.renderer->completeRoot(1, {});
  LoomLibraries::detach(*surface);
  EXPECT_EQ(
      seen, (std::vector<std::string>{"started", "created 2", "updated 2", "deleted 2", "stopped"}));
}

TEST_F(LoomLibrariesTest, ACustomLayoutPlacesTheChildren) {
  ASSERT_EQ(
      loom::define(
          "test.layout",
          [](loom::Api& api) {
            api.defineProp("extLayout").selectsLayout();
            // A row with a 5 DIP gap, as tall as its tallest child.
            api.defineLayout("test.row", [](loom::LayoutContext& context, const loom::Constraints&) {
              float x = 0;
              float height = 0;
              for (const auto child : context.children()) {
                const auto measured = context.measure(child, loom::Constraints{});
                context.place(child, loom::Frame{x, 0, measured.size.width, measured.size.height});
                x += measured.size.width + 5;
                height = std::max(height, measured.size.height);
              }
              loom::Measurement result;
              result.size = {x > 0 ? x - 5 : 0, height};
              return result;
            });
          }),
      "");
  LibraryRenderer view;
  for (Tag tag = 3; tag <= 5; ++tag) {
    view.renderer->createNode(tag, "RCTView", folly::dynamic::object("collapsable", false)("width", 10)("height", 10 * (tag - 2)));
  }
  view.renderer->createNode(2, "RCTView", folly::dynamic::object("collapsable", false)("extLayout", "test.row")("alignSelf", "flex-start"));
  view.renderer->setChildren(2, {3, 4, 5});
  view.renderer->completeRoot(1, {2});
  EXPECT_EQ(view.frame(2).width, 40);
  EXPECT_EQ(view.frame(2).height, 30);
  EXPECT_EQ(view.frame(3).x, 0);
  EXPECT_EQ(view.frame(4).x, 15);
  EXPECT_EQ(view.frame(5).x, 30);
  EXPECT_EQ(view.frame(5).height, 30);
}

TEST_F(LoomLibrariesTest, NativeNodesAreMadeKeptAndReleased) {
  Tag copy = 0;
  ASSERT_EQ(
      loom::define(
          "test.native",
          [&](loom::Api& api) {
            api.defineChannel("test.copy", [&](loom::NodeTree& tree, const loom::ChannelMessage& message) {
              if (message.words.at(0) == 0) {
                copy = tree.instantiate(3);
                tree.insertChild(2, copy);
              } else if (message.words.at(0) == 1) {
                tree.detach(copy);
              } else {
                tree.release(copy);
              }
              tree.applyChanges();
            });
          }),
      "");
  LibraryRenderer view;
  view.renderer->createNode(3, "RCTView", folly::dynamic::object("collapsable", false)("width", 12)("height", 7));
  view.renderer->createNode(2, "RCTView", folly::dynamic::object("collapsable", false));
  view.renderer->setChildren(2, {3});
  view.renderer->completeRoot(1, {2});
  auto surface = makeSurface(view);
  const auto channel = LoomLibraries::channelIndex("test.copy");
  loom::ChannelMessage message;
  message.words = {0};
  LoomLibraries::deliver(channel, *surface, *view.renderer, message);
  ASSERT_NE(copy, 0);
  EXPECT_NE(copy, 3);
  EXPECT_EQ(view.frame(copy).width, 12);
  EXPECT_EQ(view.frame(copy).y, 7); // under the template
  EXPECT_TRUE(view.renderer->exists(copy));
  message.words = {1};
  LoomLibraries::deliver(channel, *surface, *view.renderer, message);
  EXPECT_TRUE(view.renderer->exists(copy)); // kept off the tree
  message.words = {2};
  LoomLibraries::deliver(channel, *surface, *view.renderer, message);
  view.renderer->completeRoot(1, {2});
  EXPECT_FALSE(view.renderer->exists(copy));
}

TEST_F(LoomLibrariesTest, AChannelNameIsDefinedOnce) {
  ASSERT_EQ(
      loom::define(
          "test.once",
          [](loom::Api& api) { api.defineChannel("test.shared", [](loom::NodeTree&, const loom::ChannelMessage&) {}); }),
      "");
  EXPECT_NE(
      loom::define(
          "test.again", [](loom::Api& api) { api.defineChannel("test.shared", [](loom::NodeTree&, const loom::ChannelMessage&) {}); })
          .find("test.once"),
      std::string::npos);
}

TEST_F(LoomLibrariesTest, ConflictsAreRefusedNamingBothLibraries) {
  ASSERT_EQ(loom::define("test.first", [](loom::Api& api) { api.defineProp("extShared"); }), "");
  const auto error = loom::define("test.second", [](loom::Api& api) { api.defineProp("extShared"); });
  EXPECT_NE(error.find("test.first"), std::string::npos);
  EXPECT_NE(error.find("test.second"), std::string::npos);
  EXPECT_NE(error.find("extShared"), std::string::npos);
}

TEST_F(LoomLibrariesTest, ADefinitionThatTakesOverReplacesAProp) {
  defineBox();
  ASSERT_EQ(
      loom::define(
          "test.bigger",
          [](loom::Api& api) {
            api.defineProp("extBox").takesOver().layout().expand(
                [](const loom::PropValue& side, const loom::Environment&, loom::ExpandedProps& emit) {
                  emit.set(loom::Key::Width, side.asNumber() * 2);
                });
          }),
      "");
  LibraryRenderer view;
  view.create(folly::dynamic::object("extBox", 10));
  EXPECT_EQ(view.frame().width, 20);
}

TEST_F(LoomLibrariesTest, AReactNativePropCannotBeRedefined) {
  const auto error = loom::define("test.rn", [](loom::Api& api) { api.defineProp("opacity"); });
  EXPECT_NE(error.find("React Native"), std::string::npos);
}

TEST_F(LoomLibrariesTest, DefinitionsAfterARendererStartedAreRefused) {
  LibraryRenderer view;
  const auto error = loom::define("test.late", [](loom::Api& api) { api.defineProp("extLate"); });
  EXPECT_NE(error.find("after Loom started"), std::string::npos);
}

} // namespace
} // namespace facebook::react
