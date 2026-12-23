# Supported libraries

Most libraries work on Loom unchanged, with no Loom-specific setup. The interfaces Loom keeps for them are listed in [What Loom presents to libraries](/docs/libraries/contracts).

One library needs more than these contracts: Reanimated's layout animations and shared element
transitions. Loom builds a small adapter into the app for it, automatically. See
[Reanimated](/docs/motion/reanimated).

## Verified libraries

Each library below has a self-checking screen in Loom's compatibility app that exercises its native side (mounting, layout, measuring, commands,
state from native code, events) and compares the results with what the library should
produce. The screens run on iOS and Android devices, with JavaScript on the main thread and on
its own thread, on the React Native release of the Loom line.

| Library                                | Version           | Notes                                                                                            |
| -------------------------------------- | ----------------- | ------------------------------------------------------------------------------------------------ |
| react-native-reanimated                | 4.7.1, 4.8.0, 4.8.1, 4.9.0 | Animations, layout animations, shared element transitions. See [Reanimated](/docs/motion/reanimated)   |
| react-native-worklets                  | 0.13.x, 0.14.x and 0.15.x |                                                                                                  |
| react-native-screens                   | 4.30.1            | With @react-navigation/native-stack: push, pop, header, modal, transparent modal                 |
| @react-navigation/native-stack         | 7.21.0            |                                                                                                  |
| @react-navigation/bottom-tabs          | 7.21.0            |                                                                                                  |
| react-native-safe-area-context         | 5.11.1            | Insets and `SafeAreaView` layout from native state                                               |
| react-native-gesture-handler           | 3.5.2             | Gesture detectors mount and lay out; touch handling is checked with a separate touch-driven flow |
| @gorhom/bottom-sheet                   | 5.2.14            | Built on Reanimated and gesture-handler                                                          |
| react-native-keyboard-controller       | 1.23.0            |                                                                                                  |
| react-native-unistyles                 | 3.8.1             | Style updates applied from C++ to mounted views. Trees fold, see [UI kits](#ui-kits)              |
| nativewind                             | 5.0.0-rc.2        | With Tailwind 4. Trees render unfolded, see [UI kits](#ui-kits)                                  |
| uniwind                                | 1.14.1            | With Tailwind 4. Trees fold, see [UI kits](#ui-kits)                                             |
| tamagui                                | 3.3.3             | Runtime and compiler mode. React Native's own `View` and `Text` still fold, see [UI kits](#ui-kits) |
| @shopify/flash-list                    | 2.3.3             |                                                                                                  |
| @legendapp/list                        | 3.7.2             | Including `scrollToIndex`                                                                        |
| react-native-pager-view                | 10.0.0            | Including `setPage`                                                                              |
| @shopify/react-native-skia             | 2.14.0            |                                                                                                  |
| react-native-svg                       | 15.16.1           | Custom layout and measuring                                                                      |
| lottie-react-native                    | 7.5.0             |                                                                                                  |
| react-native-webview                   | 14.0.1            |                                                                                                  |
| react-native-maps                      | 1.29.11           |                                                                                                  |
| react-native-video                     | 6.19.3            | Playback needs network access on the device                                                      |
| react-native-vision-camera             | 5.2.4             | Real camera preview (Nitro props with JS-only values)                                            |
| @react-native-community/slider         | 5.2.2             | Intrinsic size measured as on Fabric                                                             |
| @react-native-community/datetimepicker | 9.3.0             |                                                                                                  |
| react-native-linear-gradient           | 2.8.3             |                                                                                                  |

## UI kits

Style libraries work with Loom without any setting. What differs between them is whether their trees fold
([view folding](/docs/rendering/folding)): folding applies to a tree of React Native's own `View` and `Text`, so a
library that puts its own components in their place renders that tree unfolded, correctly, unless the component tells
Loom what it does. It does that with [`loomHost`](/docs/libraries/wrapping-view-text), one
function on the component.

Wrap the Metro config in `withLoom` last, after the library's own wrapper. The library's Metro plugin then sees the app's
`react-native` imports and may redirect them to its components, while React Native's own files resolve as they do
without the plugin.

### Adapters are temporary

`loomHost` is new, and Loom's public API for libraries is still being settled; it may change before it is stable. Until
the libraries adopt it, Loom ships adapters for Unistyles and Uniwind (`react-native-loom/adapters`). An adapter sets
`loomHost` on the library's components from outside, which means importing files that are not part of the library's
public API. That is why adapters are temporary:

- An adapter runs only when the installed major version is one it was written for and every file it imports exists,
  and it checks what it imports before it sets anything. A release that changes those files makes the adapter step
  aside: the trees render unfolded, as without Loom's adapter, and nothing breaks.
- Each adapter is removed once its library ships `loomHost` itself. The sections below say what each library needs to
  do for that.

### Unistyles

Today: folds, through Loom's adapter (Unistyles 3, tested on 3.8.1). Unistyles replaces `View` and `Text` with wrappers
that link each styled node to its native registry; the adapter makes the same link for the nodes of a folded block.
Theme switches reach folded nodes from C++ with no render, and scoped themes work.

What Unistyles needs to do is in [Style libraries](/docs/libraries/style-libraries#unistyles).

### Uniwind

Today: folds, through Loom's adapter (Uniwind 1, tested on 1.14.1). Uniwind replaces `View` and `Text` with wrappers that
resolve `className` with a hook; the adapter resolves it with Uniwind's own style store for the nodes of a folded block
and follows what each style depends on, so a theme switch (`dark:` classes) or an orientation change updates folded
nodes with no render.

What Uniwind needs to do is in [Style libraries](/docs/libraries/style-libraries#uniwind).

### NativeWind

Today: renders unfolded, correctly, on both lines; there is no adapter. NativeWind 5 (`react-native-css`) keeps state per
styled element: rule observers, CSS variables and container queries inherited through context, and interaction state for
hover, focus and active. A folded node has no component to keep that state in, so an adapter from outside would have
to reimplement it. NativeWind 4 creates the elements itself through its JSX import source, so the compiler leaves those
files as plain JSX.

What NativeWind needs to do is in [Style libraries](/docs/libraries/style-libraries#nativewind).

### Tamagui

Today: works in runtime mode and in compiler mode, with no adapter. Tamagui's components are its own, so they render as
Tamagui renders them, and React Native's own `View` and `Text` next to them fold. Its compiler flattens its components
into its own `View`, which Loom leaves alone, so compiler mode needs nothing from Loom. The compiler
(`@tamagui/metro-plugin`) runs on Metro 0.84 to 0.87, which React Native 0.87 and 0.88 use.

What Tamagui needs to do is in [Style libraries](/docs/libraries/style-libraries#tamagui).

### Emotion and other JSX import sources

A library that creates the elements itself, through a JSX import source other than React's or a JSX pragma, makes the
compiler leave the file as plain JSX: its runtime does work when the element is created, which a folded tree never does.
To fold, such a library would put `loomHost` on the components it renders instead.

A library that reaches into the renderer can also talk to Loom directly; see
[Supporting Loom in your library](/docs/libraries/).

Libraries that render with Loom's own JS renderer or bind signals need nothing extra: they see the same host components ([Loom's JS renderer](/docs/rendering/js-renderer)).

A library that works on the same React Native version is expected to work on Loom, listed or not. One that does not is a Loom bug: report a minimal reproduction.

## New React Native releases and library releases

Some library releases predate the newest React Native minor and declare support only up to the one
before it (an older Reanimated on a newer React Native minor, for example). Where such a release fails to build or
misbehaves on the new minor itself, independently of Loom, Loom's integration applies the smallest build-level fix
that makes it work, without modifying `node_modules`.

## Patching React Native

An app's patch to `react-native` (pnpm `patchedDependencies`, patch-package or Yarn patches) keeps working. A file Loom does not replace carries the patch through to the build. For a file Loom replaces, Loom applies the same patch to its own copy, hunk by hunk, each time it materializes the tree. A hunk that already holds is skipped, and one that does not fit is reported as a warning naming the file, because Loom changes that code.

To change a file Loom replaces in a way the app's patch cannot express, patch `react-native-loom` itself: the files under its `src` folder are what the tree is built from, and a change to them materializes the tree again on the next build. Edits made inside `node_modules/.loom/react-native` are overwritten.

