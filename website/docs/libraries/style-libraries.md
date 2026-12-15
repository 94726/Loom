# Style libraries

What a style library needs to do so Loom's adapter for it can be removed, or so its trees fold. Each section starts from where the library stands today: [Supported libraries](/docs/compatibility/libraries#ui-kits).

## Unistyles

What Unistyles needs to do so the adapter can be removed:

- Put `loomHost` on the `View` and `Text` its Babel plugin points to. For a style with a unistyle it returns the ref
  callback its wrapper passes today: `UnistylesShadowRegistry.add(ref, style, scope)`, and a cleanup that calls
  `remove(ref)`. It forwards the caller's ref (`env.ref`) and reads `ScopedThemeContext` with `env.read`.
- Nothing else: the registry stays private to Unistyles.

## Uniwind

What Uniwind needs to do so the adapter can be removed:

- Put `loomHost` (with `mapsProps`) on its `View` and `Text`. It returns the props its wrapper passes to React Native's
  component, from `UniwindStore.getStyles` with the `UniwindContext` read through `env.read`, and a `subscribe` to the
  style's dependencies through `UniwindListener`.
- For `Text`, the same props its `Text` adds (line breaks, `numberOfLines` from line clamping, the accent color as
  `selectionColor`). A `Text` with a press handler is never folded, so its pressed state is not needed.

## NativeWind

What NativeWind needs to do for its trees to fold:

- Put `loomHost` (with `mapsProps`) on the components it puts in place of `View` and `Text`: a function from the props
  and what it reads (variables and containers, through `env.read`) to the props it renders, and a `subscribe` to the
  rules, media queries and variables the result depends on.
- Keep a node's own state with `env.state` and `env.invalidate()` where it needs it (interaction states); an element
  with press or focus handlers is never folded, so most of it is not needed for a folded node.

Separately from Loom: NativeWind 5 needs <!--expo-->`expo` and `@expo/metro-config` installed in an app that is not an Expo app, and<!--/expo-->
the `lightningcss` that `react-native-css` was built against (1.30.1).

## Tamagui

What Tamagui needs to do:

- Support Metro 0.88 in `@tamagui/metro-plugin`, for React Native 0.89: today it stops with "requires the Metro 0.84 to
  0.87 resolver contract".
- Optionally, for its own components to fold: `loomHost` (with `mapsProps`) on the `View` its compiler and its styled
  components render, resolving theme tokens with the theme read through `env.read` and a `subscribe` to theme changes.
