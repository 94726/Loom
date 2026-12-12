/* Copyright (c) Meta Platforms, Inc. and affiliates. */

#pragma once

/**
 * The Loom API (LOOM_API_VERSION 1): what a library defines for Loom's renderer, and what its callbacks work with.
 *
 *   loom::define("acme.css", [](loom::Api& api) {
 *     api.defineProp("css").expand([](const loom::PropValue& css, const loom::Environment&, loom::ExpandedProps& out) {
 *       if (const auto* background = css.get("background")) {
 *         out.set(loom::Key::BackgroundColor, *background);
 *       }
 *     });
 *   });
 *
 * Definitions are process-wide and made before the first React instance starts (the generated registration of the
 * installed packages, or a library's own startup). A definition made later is refused with a message.
 *
 * - Vocabulary: props and style keys (one kind: Loom hoists `style`), with what they do to a node (flags), what they
 *   stand for (`expand`), when they change (`onChange`) and their value type.
 * - Commit pipeline: `onCommit(phase, filter, callback)` on the commit thread, with the commit's change set and the
 *   surface's node tree (read, patch, lay out alone, make nodes natively).
 * - Messages: channels from JavaScript, ordered with commits; node events back to a node's handlers
 *   (`NodeTree::sendEvent`, from any thread through `NodeTree::poster`). Synchronous calls and events that are not a
 *   node's are React Native's own: a C++ TurboModule (`registerCxxModuleToGlobalModuleMap`).
 * - Components: traits per component name (prop diffs, a custom layout), custom layouts by name, launch-snapshot
 *   persistence.
 * - Mount pipeline (LoomMount.h), native values and the renderer handle (Loom.h).
 */

#include <cmath>
#include <deque>
#include <functional>
#include <initializer_list>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <folly/dynamic.h>

#include <react/loom/LoomMount.h>
#include <react/loom/LoomTypes.h>
#include <react/renderer/core/ReactPrimitives.h>

namespace facebook::react::loom {

/** What an expansion may read. Window sizes are in DIP. */
struct Environment {
  float windowWidth{0};
  float windowHeight{0};
  float fontScale{1};
  bool dark{false};
  /** The system asks for reduced motion. */
  bool reduceMotion{false};
};

/** The environment now (any thread). */
Environment currentEnvironment();

/** A Loom setting by the name apps set it under (`transitions`, ...); bool settings are 0 or 1. Process-wide. */
std::optional<int> setting(std::string_view name);

/** Where an expansion's output goes. */
class ExpandedProps {
 public:
  void set(PropKey key, PropValue value) {
    props_.set(key, std::move(value));
  }
  void set(std::string_view name, PropValue value) {
    props_.set(PropKeys::idOf(name), std::move(value));
  }
  const Props& props() const {
    return props_;
  }

 private:
  Props props_;
};

/** A node of a surface. */
struct NodeRef {
  SurfaceId surface{0};
  Tag tag{0};
};

/** Whether the props an expansion produces lose to the props the element sets itself (`Below`), or win (`Above`). */
enum class Precedence : uint8_t { Below, Above };

/** A message from JavaScript on a channel (`defineChannel`): numbers and values, in the order they were written. */
struct ChannelMessage {
  Tag tag{0};
  std::vector<double> words;
  std::vector<PropValue> values;
};

/** A size in DIP. */
struct LayoutSize {
  float width{0};
  float height{0};
};

/** A frame in DIP, relative to the parent's border box. */
struct Frame {
  float x{0};
  float y{0};
  float width{0};
  float height{0};
};

/** Size constraints in DIP; an unbounded maximum is infinity. */
struct Constraints {
  float minWidth{0};
  float maxWidth{std::numeric_limits<float>::infinity()};
  float minHeight{0};
  float maxHeight{std::numeric_limits<float>::infinity()};
};

/** A laid-out size and the first baseline from the top (NaN when there is none). */
struct Measurement {
  LayoutSize size;
  float baseline{std::numeric_limits<float>::quiet_NaN()};
};

class NodeTree;
/** Runs a task on a surface's commit thread, in order with its commits. Any thread; nothing once the surface is gone. */
using CommitPoster = std::function<void(std::function<void(NodeTree&)>)>;

namespace internal {
/** What Loom provides behind `NodeTree`. Only Loom implements it. */
class NodeTreeAccess {
 public:
  virtual ~NodeTreeAccess() = default;
  virtual SurfaceId surface() const = 0;
  virtual Tag rootTag() const = 0;
  virtual bool componentNameOf(Tag tag, std::string& name) const = 0;
  virtual const Props* propsOf(Tag tag) const = 0;
  virtual std::vector<Tag> childrenOf(Tag tag) const = 0;
  virtual Tag parentOf(Tag tag) const = 0;
  virtual bool layoutSizeOf(Tag tag, float& width, float& height) const = 0;
  virtual bool frameOf(Tag tag, Frame& frame) const = 0;
  virtual bool layoutIsRtl(Tag tag) const = 0;
  virtual bool measureSubtree(Tag tag, float crossSize, bool horizontal, float& width, float& height) = 0;
  virtual bool measure(Tag tag, const Constraints& constraints, LayoutSize& size) = 0;
  virtual void updateProps(Tag tag, const Props& patch) = 0;
  virtual void setText(Tag tag, std::string text) = 0;
  virtual bool insertChild(Tag parent, Tag child, Tag before) = 0;
  virtual bool removeChild(Tag parent, Tag child) = 0;
  virtual Tag instantiate(Tag templateTag) = 0;
  virtual bool detach(Tag tag) = 0;
  virtual void release(Tag tag) = 0;
  virtual void sendEvent(Tag tag, const std::string& name, folly::dynamic payload) = 0;
  virtual void applyChanges() = 0;
  virtual std::vector<Tag> takeRestoredChildren(Tag tag) = 0;
  virtual std::shared_ptr<void> surfaceState(const std::string& key, const std::function<std::shared_ptr<void>()>& make) = 0;
  virtual CommitPoster poster() = 0;
};
} // namespace internal

/**
 * The node tree of one surface, on its commit thread: what a commit callback or a channel handler works with. Valid
 * only inside the callback it was given to; keep a `poster()` to come back later from any thread.
 */
class NodeTree {
 public:
  explicit NodeTree(internal::NodeTreeAccess& access) : access_(access) {}

  SurfaceId surface() const {
    return access_.surface();
  }
  Tag rootTag() const {
    return access_.rootTag();
  }

  // ---- Reads ------------------------------------------------------------------------------------------
  /** The node's component name (`View`, `Paragraph`, ...), or nullopt for a node that does not exist. */
  std::optional<std::string> componentNameOf(Tag tag) const {
    std::string name;
    return access_.componentNameOf(tag, name) ? std::optional<std::string>(std::move(name)) : std::nullopt;
  }
  /** The node's props, merged and hoisted, or null; valid until the node changes. */
  const Props* propsOf(Tag tag) const {
    return access_.propsOf(tag);
  }
  std::vector<Tag> childrenOf(Tag tag) const {
    return access_.childrenOf(tag);
  }
  /** The node's parent, or 0 for the root or a node that is not in the tree. */
  Tag parentOf(Tag tag) const {
    return access_.parentOf(tag);
  }
  /** The node's laid-out size, or nullopt before its first layout. */
  std::optional<LayoutSize> layoutSizeOf(Tag tag) const {
    LayoutSize size;
    return access_.layoutSizeOf(tag, size.width, size.height) ? std::optional<LayoutSize>(size) : std::nullopt;
  }
  /** The node's laid-out frame in its parent, or nullopt before its first layout. */
  std::optional<Frame> frameOf(Tag tag) const {
    Frame frame;
    return access_.frameOf(tag, frame) ? std::optional<Frame>(frame) : std::nullopt;
  }
  /** True when the node's layout direction resolved to right-to-left. */
  bool isRtl(Tag tag) const {
    return access_.layoutIsRtl(tag);
  }

  // ---- Layout alone -----------------------------------------------------------------------------------
  /**
   * Lays one subtree out on its own, `crossSize` wide (or tall when `horizontal`), and returns its size: what a
   * container that places its children itself needs before it places them. Props patched since the last commit count.
   */
  std::optional<LayoutSize> measureSubtree(Tag tag, float crossSize, bool horizontal) {
    LayoutSize size;
    return access_.measureSubtree(tag, crossSize, horizontal, size.width, size.height) ? std::optional<LayoutSize>(size)
                                                                                         : std::nullopt;
  }
  /** The same within any constraints. */
  std::optional<LayoutSize> measure(Tag tag, const Constraints& constraints) {
    LayoutSize size;
    return access_.measure(tag, constraints, size) ? std::optional<LayoutSize>(size) : std::nullopt;
  }

  // ---- Writes (take effect at the end of the commit, or at `applyChanges`) -----------------------------
  /** Patches a node's props as a React update would (library props expand). */
  void updateProps(Tag tag, const Props& patch) {
    access_.updateProps(tag, patch);
  }
  void setText(Tag tag, std::string text) {
    access_.setText(tag, std::move(text));
  }
  /** Puts `child` under `parent`, before `before` (0 appends); a child under another parent moves. */
  bool insertChild(Tag parent, Tag child, Tag before = 0) {
    return access_.insertChild(parent, child, before);
  }
  /** Takes `child` out of `parent`'s children; a node no one holds is deleted at the end of the commit. */
  bool removeChild(Tag parent, Tag child) {
    return access_.removeChild(parent, child);
  }
  /** Sends the node's event handler an event (`name` as `topAcmeEvent`), as a native event from its view would. */
  void sendEvent(Tag tag, const std::string& name, folly::dynamic payload) {
    access_.sendEvent(tag, name, std::move(payload));
  }
  /** Lays out and mounts what changed now, as one batch. */
  void applyChanges() {
    access_.applyChanges();
  }

  // ---- Native nodes -----------------------------------------------------------------------------------
  /**
   * A copy of the subtree at `templateTag` (a subtree React rendered), made natively with new tags and kept off the
   * tree until it is inserted. Its events reach the template's handlers, with the copy's tags as targets. 0 when
   * `templateTag` does not exist.
   */
  Tag instantiate(Tag templateTag) {
    return access_.instantiate(templateTag);
  }
  /** Takes a node out of its parent and keeps it alive off the tree (a recycled cell), to be inserted again. */
  bool detach(Tag tag) {
    return access_.detach(tag);
  }
  /** Lets a node made by `instantiate` or kept by `detach` go: it is deleted once it is off the tree. */
  void release(Tag tag) {
    access_.release(tag);
  }

  // ---- Persistence --------------------------------------------------------------------------------------
  /**
   * The children of `tag` that a launch snapshot restored and React has not replaced: handed over once, for a
   * component with `Persistence` that shows its own children (the caller removes or adopts them).
   */
  std::vector<Tag> takeRestoredChildren(Tag tag) {
    return access_.takeRestoredChildren(tag);
  }

  // ---- State ------------------------------------------------------------------------------------------
  /** Per-surface state of a library: made on first use, kept for the surface's life, shared by every callback. */
  template <class T>
  T& surfaceState(const std::string& key) {
    auto state = access_.surfaceState(key, [] { return std::static_pointer_cast<void>(std::make_shared<T>()); });
    return *static_cast<T*>(state.get());
  }
  /** A way back to this surface's commit thread from any thread, for work that starts elsewhere (a scroll). */
  CommitPoster poster() {
    return access_.poster();
  }

 private:
  internal::NodeTreeAccess& access_;
};

// ---- Commit pipeline --------------------------------------------------------------------------------------

/** Where in a commit a callback runs. New phases are new values; a library never sees a phase it did not ask for. */
enum class CommitPhase : uint8_t {
  /** After the commit's channel messages were delivered, before layout. */
  MessagesDelivered,
  /** Props are final for this commit except what callbacks write now (a style engine resolves here). */
  BeforeLayout,
  /** After layout, before the batch mounts. */
  LayoutDone,
  /** Nodes were deleted: they are gone from the tree (`ChangeSet::deleted`). */
  NodesDeleted,
  /** The surface started (its first commit). */
  SurfaceStarted,
  /** The surface stopped; its state is released after this. */
  SurfaceStopped,
};

/**
 * Which commits and nodes a callback sees. Empty lists match everything; a phase whose callbacks' filters match
 * nothing in a commit costs nothing for it. `channels` applies to `MessagesDelivered` (the commit carried a message on
 * one of them).
 */
struct CommitFilter {
  std::vector<std::string> components;
  std::vector<std::string> keys;
  std::vector<std::string> channels;
};

/** A node whose props changed in a commit, with the keys that changed. */
struct UpdatedNode {
  Tag tag{0};
  std::vector<PropKey> keys;
};

/** What a commit changed, restricted to the callback's filter. */
struct ChangeSet {
  std::vector<Tag> created;
  std::vector<UpdatedNode> updated;
  /** Nodes that got a new parent or a new position in their parent. */
  std::vector<Tag> moved;
  std::vector<Tag> deleted;
};

using CommitCallback = std::function<void(NodeTree& tree, const ChangeSet& changes)>;
using ChannelHandler = std::function<void(NodeTree& tree, const ChannelMessage& message)>;

// ---- Vocabulary -------------------------------------------------------------------------------------------

using ExpandFn = std::function<void(const PropValue& value, const Environment& env, ExpandedProps& out)>;
/** A prop changed on a node: `from` null when it was added, `to` null when it was removed (or its node deleted). */
using PropChangeFn = std::function<void(const NodeRef& node, const PropValue& from, const PropValue& to)>;

/**
 * A value type: how a key's raw value becomes the value Loom keeps, compares, animates and persists. Every function is
 * optional; without `parse` the raw value is kept, without `equal` values compare by `==`.
 */
struct ValueType {
  /** The value from what JavaScript set; nullopt for a value the type does not take (the prop is then null). */
  std::function<std::optional<PropValue>(const PropValue& raw)> parse;
  std::function<bool(const PropValue& a, const PropValue& b)> equal;
  /** `from` to `to` at `t` in [0, 1]: what animates the key (style transitions, view transitions). */
  std::function<PropValue(const PropValue& from, const PropValue& to, double t)> interpolate;
  /** The value as JSON-like data, and back: what launch snapshots keep. */
  std::function<folly::dynamic(const PropValue& value)> encode;
  std::function<std::optional<PropValue>(const folly::dynamic& data)> decode;
};

/** A key's value type, applied (any thread). Nullopt when the key has no type or the type has no such function. */
namespace ValueTypes {
std::optional<PropValue> interpolate(PropKey key, const PropValue& from, const PropValue& to, double t);
std::optional<folly::dynamic> encode(PropKey key, const PropValue& value);
std::optional<PropValue> decode(PropKey key, const folly::dynamic& data);
} // namespace ValueTypes

namespace internal {
struct PropSpec {
  std::string name;
  std::vector<std::string> components;
  bool needsNativeView{true};
  bool layout{false};
  bool repaintOnly{false};
  bool selectsLayout{false};
  Precedence precedence{Precedence::Below};
  bool takesOver{false};
  ExpandFn expand;
  PropChangeFn onChange;
  std::shared_ptr<const ValueType> valueType;
};
} // namespace internal

/** One prop; each call returns the builder, so definitions chain. */
class PropDefinition {
 public:
  /**
   * Only these host components, by the name the node carries (`View`, `Paragraph`) or the native view it mounts as
   * (`RCTView`): a custom element registered in React Native's view config registry matches by either. The default is
   * every host component.
   */
  PropDefinition& on(std::initializer_list<std::string> components) {
    spec_.components.assign(components.begin(), components.end());
    return *this;
  }
  PropDefinition& on(std::vector<std::string> components) {
    spec_.components = std::move(components);
    return *this;
  }
  /** False: a view whose only special props are this one can still be flattened away. */
  PropDefinition& needsNativeView(bool value) {
    spec_.needsNativeView = value;
    return *this;
  }
  /** True for a key a custom layout reads: a change dirties the node's layout and its container's. */
  PropDefinition& layout(bool value = true) {
    spec_.layout = value;
    return *this;
  }
  /** True for a key whose changes only repaint (a color, an opacity): they take the paint-only commit and animation lanes. */
  PropDefinition& repaintOnly(bool value = true) {
    spec_.repaintOnly = value;
    return *this;
  }
  /** The key's string value names a custom layout (`Api::defineLayout`) that lays out the node's children. */
  PropDefinition& selectsLayout(bool value = true) {
    spec_.selectsLayout = value;
    spec_.layout = spec_.layout || value;
    return *this;
  }
  /** Whether what `expand` produces sits under the element's own props (the default) or over them. */
  PropDefinition& precedence(Precedence value) {
    spec_.precedence = value;
    return *this;
  }
  /** Takes over a prop another library defined; the app that installed both owns the choice. */
  PropDefinition& takesOver(bool value = true) {
    spec_.takesOver = value;
    return *this;
  }
  /**
   * The keys the value stands for, on the commit thread before layout: they lay out in the same commit and take part
   * in transitions, `when`, state styles and native values like any style key. A key it stops producing is reset.
   */
  PropDefinition& expand(ExpandFn fn) {
    spec_.expand = std::move(fn);
    return *this;
  }
  /** Runs on the commit thread when the prop is added, changes or is removed. */
  PropDefinition& onChange(PropChangeFn fn) {
    spec_.onChange = std::move(fn);
    return *this;
  }
  PropDefinition& valueType(ValueType type) {
    spec_.valueType = std::make_shared<const ValueType>(std::move(type));
    return *this;
  }

 private:
  friend class Api;
  explicit PropDefinition(internal::PropSpec& spec) : spec_(spec) {}
  internal::PropSpec& spec_;
};

// ---- Components -------------------------------------------------------------------------------------------

/** What Loom does differently for a component (by its host name). Fields are only added. */
struct ComponentTraits {
  /** The view takes only the props that changed on an update (for a view whose props are patched often). */
  bool takesPropDiffs{false};
  /** The custom layout (`Api::defineLayout`) that lays out its children. */
  std::string layout;
};

/** What a custom layout works with, inside Loom's layout pass. Valid only during the call. */
class LayoutContext {
 public:
  virtual ~LayoutContext() = default;
  /** The node being laid out. */
  virtual Tag node() const = 0;
  /** Its children that lay out (not `display: none`), in order. */
  virtual const std::vector<Tag>& children() const = 0;
  virtual const Props* propsOf(Tag tag) const = 0;
  virtual bool isRtl() const = 0;
  /** The child's subtree laid out within `constraints` by whatever lays it out (Yoga, text, another layout). */
  virtual Measurement measure(Tag child, const Constraints& constraints) = 0;
  /** Where the child goes in the node (its last `measure` gave its size). */
  virtual void place(Tag child, const Frame& frame) = 0;
};

/** Lays out a node's children: measures and places each, and returns the node's own size. */
using LayoutFn = std::function<Measurement(LayoutContext& context, const Constraints& constraints)>;

/**
 * A component whose children launch snapshots keep in its viewport (a list), and that shows its own children once it
 * runs (`NodeTree::takeRestoredChildren`).
 */
struct Persistence {
  /** The component's native scroll offset along its axis, or 0. */
  std::function<double(Tag)> scrollOffset;
  /** Props the library writes on the view itself (content size, offsets): a snapshot does not keep them. */
  std::vector<std::string> transientProps;
};

// ---- Definitions -------------------------------------------------------------------------------------------

namespace internal {
struct CommitSpec {
  CommitPhase phase;
  CommitFilter filter;
  CommitCallback callback;
};
struct Definitions {
  std::string name;
  std::deque<PropSpec> props;
  std::vector<std::pair<std::string, ChannelHandler>> channels;
  std::vector<CommitSpec> commits;
  std::vector<std::pair<std::string, ComponentTraits>> traits;
  std::vector<std::pair<std::string, LayoutFn>> layouts;
  std::vector<std::pair<std::string, Persistence>> persistence;
  std::vector<BeforeMountFn> beforeMount;
  std::vector<TextPatchFn> textPatches;
};
/** Registers a library's definitions. Empty, or why they were refused. Exported by Loom. */
std::string define(Definitions&& definitions);
} // namespace internal

/** What a library defines. */
class Api {
 public:
  /** A prop, or a key inside `style` (Loom hoists `style`: they are one kind). */
  PropDefinition defineProp(std::string name) {
    definitions_.props.emplace_back();
    definitions_.props.back().name = std::move(name);
    return PropDefinition(definitions_.props.back());
  }
  /**
   * A channel of ordered messages from JavaScript (`defineChannel(name)`): `handler` runs on the commit thread, after
   * the commit's node operations and before its layout, in the order the messages were sent.
   */
  void defineChannel(std::string name, ChannelHandler handler) {
    definitions_.channels.emplace_back(std::move(name), std::move(handler));
  }
  /** `callback` at `phase` of every commit `filter` matches, on the commit thread. */
  void onCommit(CommitPhase phase, CommitFilter filter, CommitCallback callback) {
    definitions_.commits.push_back({phase, std::move(filter), std::move(callback)});
  }
  void onCommit(CommitPhase phase, CommitCallback callback) {
    onCommit(phase, {}, std::move(callback));
  }
  void componentTraits(std::string component, ComponentTraits traits) {
    definitions_.traits.emplace_back(std::move(component), std::move(traits));
  }
  /** A custom layout under `name`, chosen by a component trait or a `selectsLayout` key. */
  void defineLayout(std::string name, LayoutFn layout) {
    definitions_.layouts.emplace_back(std::move(name), std::move(layout));
  }
  void persist(std::string component, Persistence persistence) {
    definitions_.persistence.emplace_back(std::move(component), std::move(persistence));
  }

  /** `callback` before each batch mounts, on the thread that mounts it (LoomMount.h). */
  void onMount(BeforeMountFn callback) {
    definitions_.beforeMount.push_back(std::move(callback));
  }
  /** `callback` for each paragraph's props patch before it commits (LoomMount.h). */
  void onTextPatch(TextPatchFn callback) {
    definitions_.textPatches.push_back(std::move(callback));
  }

 private:
  friend std::string define(std::string name, const std::function<void(Api&)>& describe);
  internal::Definitions definitions_;
};

/**
 * Defines a library: `describe` says what it defines, and Loom registers it. Empty, or why it was refused (a prop or
 * channel another library defines, a definition made after Loom started).
 */
inline std::string define(std::string name, const std::function<void(Api&)>& describe) {
  Api api;
  api.definitions_.name = std::move(name);
  describe(api);
  return internal::define(std::move(api.definitions_));
}

} // namespace facebook::react::loom
