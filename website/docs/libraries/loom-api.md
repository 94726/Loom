---
aside: false
---

# The Loom API

A library that needs more than a JavaScript shorthand defines what it adds in C++ with the Loom API: props and style keys, channels from its JavaScript, callbacks in the commit pipeline, custom layouts, native copies of React-rendered subtrees, and a hook before each batch mounts. Loom's own list, paint and transitions packages are written only against it. This needs `LOOM_API_VERSION >= 1`.

The API is source-stable: its types only gain fields and methods, and a library built against one Loom release builds against the next. It is plain C++ with no `folly::dynamic` or string maps on the hot paths, and costs nothing for a feature no library uses.

## Defining a library

```cpp
#include <react/loom/LoomApi.h>

namespace loom = facebook::react::loom;

void acmeRegister() {
  const std::string error = loom::define("acme.css", [](loom::Api& api) {
    api.defineProp("css")
        .layout()
        .expand([](const loom::PropValue& css, const loom::Environment& environment, loom::ExpandedProps& out) {
          if (const auto* background = css.get("bg")) {
            out.set(loom::Key::BackgroundColor, *background);
          }
          if (const auto* pad = css.get("pad")) {
            out.set(loom::Key::Padding, *pad);
          }
        });
  });
}
```

`loom::define` returns an empty string, or why the definition was refused. Definitions are process-wide and made before the first React instance starts, so call it from your library's startup, not from a view. Loom refuses a definition made later, a prop or channel another library already defines (unless the prop says `takesOver()`), and a prop that is one of React Native's own. The error names both libraries.

A library that ships in an app's `react-native-loom` packages is registered by `loom materialize`; any other library calls its registration function from its own startup code.

## Props

`api.defineProp(name)` defines a prop, or a key inside `style`: Loom hoists `style`, so they are one kind. Each option returns the definition, so they chain.

### `expand`

Turns the value into other props and style keys, on the commit thread before layout. `ExpandedProps::set` takes a key (`loom::Key::Width`, or `loom::PropKeys::idOf("glow")`) and a typed value. What it emits lays out in the commit that carries the prop and takes part in transitions, `when`, state styles and native values like any style key. Removing the prop, or an expansion that stops emitting a key, resets what it had emitted.

`Environment` has the window size, the font scale, the color scheme and whether the system asks for reduced motion. An expansion that reads it runs again when the window changes.

### `precedence`

`Precedence::Below` is the default: the element's own props win, and an element that sets an emitted key itself owns it from then on. `Precedence::Above` is for a theme or a design system that has to win: the expansion's keys replace the element's, and the element's later writes to them are set back.

### `layout`

True for a key whose changes change layout, or that a custom layout reads: a change dirties the node's layout and its container's. A prop that only emits keys needs it only when what it emits is layout.

### `repaintOnly`

For a prop that only repaints (a color, an opacity, a transform): its changes take the paint-only commit and the animation lanes. It must not emit layout keys.

### `needsNativeView`

`needsNativeView(false)` for a prop that decorates a view without needing a native view of its own: a view whose only special props are such props can still be flattened away. A prop with `onChange` keeps its node's view unless it says so.

### `onChange`

`(node, from, to)` on the commit thread when the prop is added (`from` null), changes, or is removed (`to` null, also when its node is deleted). It gets the surface and tag of the node and must not touch views.

### `valueType`

How the key's raw value becomes the value Loom keeps. Every function is optional:

- `parse` turns what JavaScript set into the typed value, or refuses it (the prop is then null).
- `equal` compares two values; the default is `==`.
- `interpolate` gives the value between two at `t`: what animates the key in style transitions and view transitions.
- `encode` and `decode` turn it into JSON-like data and back: what launch snapshots keep.

`loom::ValueTypes::interpolate`, `encode` and `decode` apply a key's type from any thread.

### `selectsLayout`

The key's string value names a custom layout (below) that lays out the node's children.

### `on`

`on({"View", "Paragraph"})` restricts the prop to the components Loom's nodes carry those names for, or the native views they mount as. The default is every host component.

### `takesOver`

Takes over a prop another library defined. The app that installed both owns that choice.

## Channels

```cpp
api.defineChannel("acme.pager.scrollTo", [](loom::NodeTree& tree, const loom::ChannelMessage& message) {
  auto& state = tree.surfaceState<PagerState>("acme.pager");
  state.page = static_cast<int>(message.words.at(0));
  tree.applyChanges();
});
```

Ordered messages from JavaScript. `defineChannel(name)` from `react-native-loom` returns a sender; each message carries a node tag, numbers and typed values, and is written into the same buffer as the commit it belongs to. The handler runs on the commit thread, after the commit's node operations and before its layout, in the order JavaScript sent them.

## Calls and events

A call from JavaScript that returns a value, and an event back to JavaScript, go through a C++ TurboModule. A C++ TurboModule method is a JSI host function, so a synchronous call costs what any JSI call costs. Register it with `registerCxxModuleToGlobalModuleMap` from the same startup function and read it with `TurboModuleRegistry.get(name)` in JavaScript. An `AsyncCallback` made from a JavaScript function calls it back on the JavaScript thread from any thread.

```cpp
class AcmePagerModule : public facebook::react::TurboModule {
 public:
  explicit AcmePagerModule(std::shared_ptr<facebook::react::CallInvoker> jsInvoker)
      : TurboModule("AcmePager", std::move(jsInvoker)) {
    methodMap_["pageCount"] = MethodMetadata{0, [](jsi::Runtime&, TurboModule&, const jsi::Value*, size_t) {
      return jsi::Value(3);
    }};
  }
};

facebook::react::registerCxxModuleToGlobalModuleMap("AcmePager", [](auto jsInvoker) {
  return std::make_shared<AcmePagerModule>(std::move(jsInvoker));
});
```

## The commit pipeline

```cpp
api.onCommit(loom::CommitPhase::LayoutDone, loom::CommitFilter{{"AcmePager"}, {}, {}},
    [](loom::NodeTree& tree, const loom::ChangeSet& changes) {
      for (const auto tag : changes.created) { /* a pager mounted */ }
    });
```

`onCommit(phase, filter, callback)` runs the callback on the commit thread at that phase of every commit the filter matches. The filter's lists are components, keys and channels; an empty list matches everything, and a phase whose filters match nothing in a commit costs nothing for it. The `ChangeSet` holds what the commit created, updated (with the keys that changed), moved and deleted, restricted to the filter.

### `MessagesDelivered`

After the commit's channel messages were delivered, before layout. Its `channels` filter matches commits that carried a message on one of them.

### `BeforeLayout`

Props are final for this commit except what callbacks write now: where a style engine resolves.

### `LayoutDone`

After layout, before the batch mounts.

### `NodesDeleted`

Nodes were deleted and are gone from the tree.

### `SurfaceStarted` and `SurfaceStopped`

The surface's first commit, and the surface stopping. Its state is released after `SurfaceStopped`.

## The node tree

A `NodeTree` is one surface's tree on its commit thread: what a commit callback or a channel handler works with, valid only inside that callback.

- Reads: `rootTag`, `componentNameOf`, `propsOf`, `childrenOf`, `parentOf`, `layoutSizeOf`, `frameOf`, `isRtl`.
- Layout alone: `measureSubtree` lays one subtree out on its own and returns its size, and `measure` does the same within any constraints.
- Writes, applied at the end of the commit or at `applyChanges`: `updateProps` (library props expand), `setText`, `insertChild`, `removeChild`, `sendEvent`.
- Native nodes: `instantiate` copies a subtree React rendered under new tags, kept off the tree until inserted; its events reach the template's handlers. `detach` keeps a node alive off the tree (a recycled cell), and `release` lets one go.
- State: `surfaceState<T>(key)` is made on first use and kept for the surface's life. `poster()` is a way back to the commit thread from any thread, in order with its commits; it does nothing once the surface is gone.

## Components and layout

`componentTraits(component, traits)` says what Loom does differently for a component: `takesPropDiffs` for a view whose props are patched often (it takes only what changed), and `layout` to lay its children out with a custom layout.

`defineLayout(name, layout)` adds a custom layout. It gets a `LayoutContext` with the node's laid-out children, measures each with `measure(child, constraints)` (by whatever lays it out: Yoga, text, another layout), places each with `place(child, frame)`, and returns the node's own size.

`persist(component, persistence)` makes launch snapshots keep a component's children in its viewport (a list): `scrollOffset` gives its native scroll offset, and `transientProps` are the props the library writes on the view itself, which a snapshot does not keep. Once it runs, the component takes the restored children with `NodeTree::takeRestoredChildren`.

## Mounting

`onMount(callback)` runs before each batch mounts, on the thread that mounts it, with the batch (`MountBatch`) and the mounted geometry (`MountGeometry`). It can read and change each operation's props and frame, take operations out to mount later, and append frames and props: what layout and view transitions are built on. After `watchTextSizes()`, `MountGeometry::resizedTexts` names the paragraphs whose font sizes a commit changed, `previousTextOf` and `textOf` give what they drew before and after it, and `MountBatch::setText` makes a paragraph draw a content in between (`TextContent::between`). `onTextPatch(callback)` sees each paragraph's props patch before it commits. Both are in `react/loom/LoomMount.h`.

## Frames, signals and native values

`react/loom/Loom.h` holds what a library uses outside the commit pipeline:

- `loom::onDisplayFrame(callback)` calls back on each display frame with its timestamp until the returned subscription ends.
- `loom::Signals::set(id, value)` writes a native signal from any thread, and `Signals::onDemand` says when something reads it.
- `loom::ExpressionTable` compiles native value expressions once and evaluates them for a context, and `ExpressionTable::onSourceChanged` hears when a source they read changes.
- `loom::isBound(tag, key)` says whether a native value drives a key of a view, and `loom::reportScroll` feeds a scroll view's offset to scroll sources.
- `loom::setting(name)` reads a Loom setting, and `loom::currentEnvironment()` the environment.

See [Native values](/docs/libraries/native-values), [Custom native values](/docs/libraries/custom-sources) and [Animating from C++](/docs/libraries/animating).

## Without Loom

The Loom API exists only under the Loom renderer. A library that supports both guards its Loom code the way it guards any native Loom code (see [Detect Loom and build](/docs/libraries/setup)).
