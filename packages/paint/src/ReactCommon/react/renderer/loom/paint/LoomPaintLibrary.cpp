// `paint` and `warp` on the Loom API: the props reach LoomPaint, which the platforms draw from; hits and image export
// reach JavaScript through a C++ TurboModule (`LoomPaint`).

#if LOOM_RENDERER

#include <react/loom/LoomApi.h>

#include <ReactCommon/CxxTurboModuleUtils.h>
#include <ReactCommon/TurboModule.h>
#include <glog/logging.h>
#include <jsi/JSIDynamic.h>
#include <react/bridging/Bridging.h>

#include <cmath>
#include <mutex>
#include <unordered_map>
#include <vector>

#include "LoomPaint.h"

namespace facebook::react {

namespace {

/** The `paint` and `warp` of each node that has either, and the program last compiled for a plain `paint`. */
struct PaintNodes {
  struct Entry {
    SurfaceId surface{0};
    loom::PropValue paint;
    loom::PropValue warp;
    loom::PropValue compiledPaint;
    loom::PropValue compiledWarp;
    bool compiled{false};
  };
  std::mutex mutex;
  std::unordered_map<Tag, Entry> nodes;
  std::vector<Tag> dirty;
  loom::PropValue lastValue;
  std::shared_ptr<const void> lastProgram;
};

PaintNodes& nodes() {
  static PaintNodes instance;
  return instance;
}

void set(const loom::NodeRef& node, bool isPaint, const loom::PropValue& value) {
  auto& state = nodes();
  std::lock_guard lock(state.mutex);
  if (value.isNull() && state.nodes.find(node.tag) == state.nodes.end()) {
    return; // nothing to remove: a node of a stopped surface is released after its state
  }
  auto& entry = state.nodes[node.tag];
  entry.surface = node.surface;
  (isPaint ? entry.paint : entry.warp) = value;
  state.dirty.push_back(node.tag);
}

void apply(PaintNodes& state, Tag tag) {
  const auto found = state.nodes.find(tag);
  if (found == state.nodes.end()) {
    return;
  }
  auto& entry = found->second;
  const bool hasPaint = !entry.paint.isNull();
  const bool hasWarp = !entry.warp.isNull();
  if (!hasPaint && !hasWarp) {
    LoomPaint::shared().removeProgram(tag);
    state.nodes.erase(found);
    return;
  }
  if (entry.compiled && entry.compiledPaint == entry.paint && entry.compiledWarp == entry.warp) {
    return;
  }
  try {
    if (hasPaint && !hasWarp && entry.paint.isObject() && state.lastProgram != nullptr &&
        entry.paint.identical(state.lastValue)) {
      LoomPaint::shared().setProgram(tag, state.lastProgram);
    } else {
      folly::dynamic program = hasPaint
          ? entry.paint.toDynamic()
          : folly::dynamic::object("v", 1)("below", folly::dynamic::array())("above", folly::dynamic::array());
      if (hasWarp) {
        program["warp"] = entry.warp.toDynamic();
      }
      auto handle = LoomPaint::shared().compileProgram(program);
      LoomPaint::shared().setProgram(tag, handle);
      if (hasPaint && !hasWarp) {
        state.lastValue = entry.paint;
        state.lastProgram = std::move(handle);
      }
    }
    entry.compiledPaint = entry.paint;
    entry.compiledWarp = entry.warp;
    entry.compiled = true;
  } catch (const std::exception& error) {
    LOG(ERROR) << "Loom paint: " << error.what();
  }
}

/**
 * `LoomPaint.watchHits(handler)`: `handler(kind, ids, x, y)` for each press on a paint's shapes.
 * `LoomPaint.exportImage(program, width, height, scale, format, quality, done)`: `done(ok, uriOrError)`.
 */
class LoomPaintModule : public TurboModule {
 public:
  ~LoomPaintModule() override {
    LoomPaint::setHitHandler(nullptr); // it holds this runtime's JS function
  }

  explicit LoomPaintModule(std::shared_ptr<CallInvoker> jsInvoker) : TurboModule("LoomPaint", std::move(jsInvoker)) {
    methodMap_["watchHits"] = MethodMetadata{1, [](jsi::Runtime& rt, TurboModule& module, const jsi::Value* args, size_t count) {
      if (count < 1 || !args[0].isObject() || !args[0].getObject(rt).isFunction(rt)) {
        return jsi::Value::undefined();
      }
      auto handler = std::make_shared<AsyncCallback<int, std::vector<int>, double, double>>(
          rt, args[0].getObject(rt).getFunction(rt), static_cast<LoomPaintModule&>(module).jsInvoker_);
      LoomPaint::setHitHandler([handler](Tag, int kind, std::vector<int> ids, double x, double y) {
        handler->call(kind, std::move(ids), x, y);
      });
      return jsi::Value::undefined();
    }};
    methodMap_["exportImage"] = MethodMetadata{7, [](jsi::Runtime& rt, TurboModule& module, const jsi::Value* args, size_t count) {
      if (count < 7 || !args[6].isObject() || !args[6].getObject(rt).isFunction(rt)) {
        throw jsi::JSError(rt, "LoomPaint.exportImage: expected (program, width, height, scale, format, quality, done)");
      }
      const double width = args[1].asNumber();
      const double height = args[2].asNumber();
      const double scale = args[3].asNumber();
      const auto format = args[4].asString(rt).utf8(rt);
      const double quality = args[5].asNumber();
      auto done = std::make_shared<AsyncCallback<bool, std::string>>(
          rt, args[6].getObject(rt).getFunction(rt), static_cast<LoomPaintModule&>(module).jsInvoker_);
      std::vector<float> frame;
      LoomPaint::shared().evaluate(jsi::dynamicFromValue(rt, args[0]), width, height, 0, frame);
      // The platforms add the bleed and apply the scale themselves: they take the size in points.
      const int pointWidth = std::max(1, static_cast<int>(std::lround(width)));
      const int pointHeight = std::max(1, static_cast<int>(std::lround(height)));
      LoomPaint::shared().exportImage(
          std::move(frame), pointWidth, pointHeight, scale, format, quality, [done](bool ok, std::string result) {
            done->call(ok, std::move(result));
          });
      return jsi::Value::undefined();
    }};
  }
};

} // namespace

void loomRegisterPaint() {
  registerCxxModuleToGlobalModuleMap("LoomPaint", [](std::shared_ptr<CallInvoker> jsInvoker) {
    return std::make_shared<LoomPaintModule>(std::move(jsInvoker));
  });
  const auto error = loom::define("loom.paint", [](loom::Api& api) {
    for (const bool isPaint : {true, false}) {
      api.defineProp(isPaint ? "paint" : "warp")
          .onChange([isPaint](const loom::NodeRef& node, const loom::PropValue&, const loom::PropValue& to) {
            set(node, isPaint, to);
          });
    }
    api.onCommit(loom::CommitPhase::LayoutDone, [](loom::NodeTree& tree, const loom::ChangeSet&) {
      auto& state = nodes();
      std::lock_guard lock(state.mutex);
      if (!state.dirty.empty()) {
        auto dirty = std::move(state.dirty);
        state.dirty.clear();
        for (const auto tag : dirty) {
          apply(state, tag);
        }
      }
      for (const auto& [tag, entry] : state.nodes) {
        if (entry.surface == tree.surface()) {
          if (const auto size = tree.layoutSizeOf(tag)) {
            LoomPaint::shared().setSize(tag, size->width, size->height);
          }
        }
      }
    });
    api.onCommit(loom::CommitPhase::SurfaceStopped, [](loom::NodeTree& tree, const loom::ChangeSet&) {
      auto& state = nodes();
      std::lock_guard lock(state.mutex);
      for (auto it = state.nodes.begin(); it != state.nodes.end();) {
        if (it->second.surface == tree.surface()) {
          LoomPaint::shared().dropTag(it->first);
          it = state.nodes.erase(it);
        } else {
          ++it;
        }
      }
    });
    api.onCommit(loom::CommitPhase::NodesDeleted, [](loom::NodeTree&, const loom::ChangeSet& changes) {
      auto& state = nodes();
      std::lock_guard lock(state.mutex);
      for (const auto tag : changes.deleted) {
        if (state.nodes.erase(tag) != 0) {
          LoomPaint::shared().dropTag(tag);
        }
      }
    });
  });
  if (!error.empty()) {
    LOG(ERROR) << "Loom paint: " << error;
    return;
  }
  static auto* sourceChanges = new loom::Subscription(loom::ExpressionTable::onSourceChanged([](uint64_t key) {
    if (LoomPaint::used()) {
      LoomPaint::shared().sourceChanged(key);
    }
  }));
  (void)sourceChanges;
}

} // namespace facebook::react

#endif // LOOM_RENDERER
