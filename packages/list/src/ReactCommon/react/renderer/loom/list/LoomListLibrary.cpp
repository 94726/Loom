// LoomList on the Loom API: its JS controller talks to the `loom.list` channel, native lists live per surface.

#if LOOM_RENDERER

#include <react/loom/LoomApi.h>

#include <ReactCommon/CxxTurboModuleUtils.h>
#include <ReactCommon/TurboModule.h>
#include <glog/logging.h>

#include "LoomListController.h"

namespace facebook::react {

namespace {

constexpr const char* kState = "loom.lists";

loom_list::ListManager& managerOf(loom::NodeTree& tree) {
  auto& manager = tree.surfaceState<loom_list::ListManager>(kState);
  manager.setSubmit(tree.poster());
  return manager;
}

/** `LoomList.cellKey(listTag, slot)`: the item a cell shows now, read from native's table without a commit. */
class LoomListModule : public TurboModule {
 public:
  explicit LoomListModule(std::shared_ptr<CallInvoker> jsInvoker) : TurboModule("LoomList", std::move(jsInvoker)) {
    methodMap_["cellKey"] = MethodMetadata{
        2, [](jsi::Runtime&, TurboModule&, const jsi::Value* arguments, size_t count) -> jsi::Value {
          if (count < 2 || !arguments[0].isNumber() || !arguments[1].isNumber()) {
            return 0;
          }
          const auto key = loom_list::ListInbox::get().cellKey(
              static_cast<Tag>(arguments[0].getNumber()), static_cast<uint32_t>(arguments[1].getNumber()));
          return static_cast<double>(key);
        }};
  }
};

} // namespace

void loomRegisterLists() {
  registerCxxModuleToGlobalModuleMap("LoomList", [](std::shared_ptr<CallInvoker> jsInvoker) {
    return std::make_shared<LoomListModule>(std::move(jsInvoker));
  });
  const auto error = loom::define("loom.lists", [](loom::Api& api) {
    api.defineChannel("loom.list", [](loom::NodeTree& tree, const loom::ChannelMessage& message) {
      managerOf(tree).apply(tree, message);
    });
    api.onCommit(
        loom::CommitPhase::MessagesDelivered,
        loom::CommitFilter{{}, {}, {"loom.list"}},
        [](loom::NodeTree& tree, const loom::ChangeSet&) { managerOf(tree).finish(tree); });
    api.onCommit(loom::CommitPhase::LayoutDone, [](loom::NodeTree& tree, const loom::ChangeSet&) {
      managerOf(tree).resized(tree);
    });
    api.onCommit(loom::CommitPhase::NodesDeleted, [](loom::NodeTree& tree, const loom::ChangeSet& changes) {
      managerOf(tree).forget(changes.deleted);
    });
    api.componentTraits("LoomListView", loom::ComponentTraits{true, {}});
    // Launch snapshots keep the cells in the list's viewport; the props the list writes on its view are its own.
    api.persist(
        "LoomListView",
        loom::Persistence{
            [](Tag tag) { return loom_list::ListInbox::get().offsetOf(tag).value_or(0.0); },
            {"loomContentSize", "loomMap", "loomOffset", "loomAnimateTo", "loomShift", "loomSticky", "loomRows",
             "loomBlank"}});
  });
  if (!error.empty()) {
    LOG(ERROR) << error;
  }
}

} // namespace facebook::react

#endif // LOOM_RENDERER
