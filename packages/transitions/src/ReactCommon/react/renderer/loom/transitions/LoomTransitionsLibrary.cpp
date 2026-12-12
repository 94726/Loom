/* Copyright (c) Meta Platforms, Inc. and affiliates. */

// Transitions on the Loom API: the `transition` style, LayoutAnimation and <ViewTransition> in the mount pipeline,
// and their JavaScript side as a C++ TurboModule (`LoomTransitions`).

#include <react/loom/LoomApi.h>

#include <ReactCommon/CxxTurboModuleUtils.h>
#include <ReactCommon/TurboModule.h>
#include <glog/logging.h>
#include <jsi/JSIDynamic.h>
#include <react/bridging/Function.h>

#include "LoomTransitions.h"
#include "LoomViewTransitions.h"

namespace facebook::react {

namespace {

std::shared_ptr<LoomTransitions> transitionsOf(const loom::MountHost& host) {
  return host.state<LoomTransitions>("transitions", [&host] {
    LoomTransitions::Host transitionsHost;
    transitionsHost.applyBatch = [host](SurfaceId surface, loom::MountBatch batch) { host.apply(surface, std::move(batch)); };
    transitionsHost.applyPaint = [host](const std::vector<std::pair<Tag, loom::Props>>& updates) {
      host.applyViewProps(updates);
    };
    transitionsHost.applyText = [host](SurfaceId surface, Tag tag, loom::Props props) {
      return host.applyTextProps(surface, tag, std::move(props));
    };
    transitionsHost.isSurfaceActive = [host](SurfaceId surface) { return host.isSurfaceActive(surface); };
    return std::make_shared<LoomTransitions>(std::move(transitionsHost));
  });
}

std::vector<LoomViewTransitions::Entry> entriesOf(const folly::dynamic& list) {
  std::vector<LoomViewTransitions::Entry> entries;
  if (!list.isArray()) {
    return entries;
  }
  entries.reserve(list.size());
  for (const auto& item : list) {
    if (!item.isArray() || item.size() < 3) {
      continue;
    }
    LoomViewTransitions::Entry entry;
    entry.name = item[0].asString();
    entry.tag = static_cast<Tag>(item[1].asInt());
    if (item[2].isString()) {
      entry.className = item[2].asString();
    }
    if (item.size() > 3 && item[3].isArray() && item[3].size() == 6) {
      const auto& values = item[3];
      entry.duration = values[0].asDouble() / 1000.0;
      entry.delay = values[1].asDouble() / 1000.0;
      for (size_t k = 0; k < 4; k++) {
        entry.easing[k] = values[2 + k].asDouble();
      }
    }
    entries.push_back(std::move(entry));
  }
  return entries;
}

/**
 * `LoomTransitions.beginViewTransition(surfaceId, entries)`, `.endViewTransition(surfaceId, entries)` and
 * `.configureNextLayoutAnimation(config, onEnd)` (true when native takes the animation; `onEnd` runs once it ended).
 */
class LoomTransitionsModule : public TurboModule {
 public:
  explicit LoomTransitionsModule(std::shared_ptr<CallInvoker> jsInvoker)
      : TurboModule("LoomTransitions", std::move(jsInvoker)) {
    methodMap_["beginViewTransition"] = MethodMetadata{2, [](jsi::Runtime& rt, TurboModule&, const jsi::Value* args, size_t count) {
      if (count >= 2 && args[0].isNumber()) {
        LoomViewTransitions::begin(static_cast<SurfaceId>(args[0].getNumber()), entriesOf(jsi::dynamicFromValue(rt, args[1])));
      }
      return jsi::Value::undefined();
    }};
    methodMap_["endViewTransition"] = MethodMetadata{2, [](jsi::Runtime& rt, TurboModule&, const jsi::Value* args, size_t count) {
      if (count >= 2 && args[0].isNumber()) {
        LoomViewTransitions::end(static_cast<SurfaceId>(args[0].getNumber()), entriesOf(jsi::dynamicFromValue(rt, args[1])));
      }
      return jsi::Value::undefined();
    }};
    methodMap_["configureNextLayoutAnimation"] =
        MethodMetadata{2, [](jsi::Runtime& rt, TurboModule& module, const jsi::Value* args, size_t count) {
          if (count < 1) {
            return jsi::Value(false);
          }
          LoomTransitions::NextAnimation next;
          if (!LoomTransitions::parseNext(jsi::dynamicFromValue(rt, args[0]), next)) {
            return jsi::Value(false);
          }
          if (count >= 2 && args[1].isObject() && args[1].getObject(rt).isFunction(rt)) {
            auto onEnd = std::make_shared<AsyncCallback<>>(
                rt, args[1].getObject(rt).getFunction(rt), static_cast<LoomTransitionsModule&>(module).jsInvoker_);
            next.onEnd = [onEnd] { onEnd->call(); };
          }
          loom::syncNextCommit();
          LoomTransitions::armNext(std::move(next));
          return jsi::Value(true);
        }};
  }
};

} // namespace

void loomRegisterTransitions() {
  registerCxxModuleToGlobalModuleMap("LoomTransitions", [](std::shared_ptr<CallInvoker> jsInvoker) {
    return std::make_shared<LoomTransitionsModule>(std::move(jsInvoker));
  });
  const auto error = loom::define("loom.transitions", [](loom::Api& api) {
    api.onMount([](const loom::MountHost& host,
                   SurfaceId surface,
                   loom::MountBatch& batch,
                   const loom::MountGeometry& geometry) -> std::function<void()> {
      // <ViewTransition>: the old views, captured before the batch that changes them mounts.
      std::shared_ptr<LoomViewTransitions::Pending> viewTransition;
      if (LoomViewTransitions::armed() && !batch.isAnimationFrame()) {
        std::vector<Tag> tags;
        tags.reserve(batch.size());
        for (size_t index = 0; index < batch.size(); ++index) {
          switch (batch.op(index)) {
            case loom::MountOp::Create:
            case loom::MountOp::Delete:
            case loom::MountOp::Layout:
            case loom::MountOp::Remove:
            case loom::MountOp::Insert:
            case loom::MountOp::UpdateProps:
              tags.push_back(batch.tag(index));
              break;
            default:
              break;
          }
        }
        viewTransition = LoomViewTransitions::beforeBatch(surface, tags);
      }
      // `transition` styles: one key lookup per batch until a view uses one.
      if (geometry.available() && (LoomTransitions::used() || loom::keepsPreviousFrames())) {
        transitionsOf(host)->processBatch(surface, batch, geometry);
      }
      if (viewTransition == nullptr) {
        return nullptr;
      }
      return [viewTransition] { LoomViewTransitions::afterBatch(viewTransition); };
    });
    api.onTextPatch([](const loom::MountHost& host,
                       SurfaceId surface,
                       Tag tag,
                       const loom::Props& current,
                       const loom::Props& patch) -> std::optional<loom::Props> {
      const auto* next = patch.get(loom::Key::Color);
      const auto* previous = current.get(loom::Key::Color);
      if (next == nullptr || previous == nullptr || !next->isNumber() || !previous->isNumber() || *next == *previous) {
        return std::nullopt;
      }
      // Looked up, not registered: a key no one registered is on no node, and registering it would turn every batch's
      // `transition` work on for an app that never uses one.
      const auto transitionKey = loom::PropKeys::find("transition");
      if (transitionKey == 0) {
        return std::nullopt;
      }
      const auto* transition = patch.get(transitionKey);
      if (transition == nullptr) {
        transition = current.get(transitionKey);
      }
      if (transition == nullptr || transition->isNull()) {
        return std::nullopt;
      }
      auto shown = transitionsOf(host)->textColor(surface, tag, *previous, *next, *transition);
      if (!shown) {
        return std::nullopt;
      }
      loom::Props rewritten = patch;
      rewritten.set(loom::Key::Color, std::move(*shown));
      return rewritten;
    });
  });
  if (!error.empty()) {
    LOG(ERROR) << "Loom transitions: " << error;
  }
}

} // namespace facebook::react
