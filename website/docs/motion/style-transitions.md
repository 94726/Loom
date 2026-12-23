---
aside: false
---

# Animating style changes

With [`@react-native-loom/transitions`](#install) installed, add `transition` to a view's style and its changes animate natively, from the value on screen to
the new one. You write no animation code and no JavaScript runs per frame.

## Install

Add the package next to `react-native-loom`:

```sh
npm install @react-native-loom/transitions
```

It is a native module like any other: autolinking adds it on iOS (CocoaPods and Swift Package Manager) and Android. Run `npx pod-install` if the app uses CocoaPods, and rebuild the app. The `transition` style needs no import.

## Use it

```tsx
<View
  style={{
    height: open ? 160 : 80,
    opacity: open ? 1 : 0.5,
    backgroundColor: open ? '#E4572E' : '#2E86AB',
    transition: {duration: 300, easing: 'ease-out'},
  }}
/>
```

::: tip TypeScript
These types are opt-in: add Loom's `tsconfig.json` entry ([Prop types](/reference/build-tools#prop-types)).
:::

What animates: `opacity`, `backgroundColor`, `borderColor`, `borderRadius`, `transform`, the view's
layout frame (position and size), and a `Text`'s `color`, font size, line height and letter spacing. An array times properties separately, and
states such as `':pressed'` animate with it: see [Interaction states](/docs/motion/interaction-states).

## Options

### `duration`

Milliseconds. `transition: 300` is short for `{duration: 300}`. Default `250`.

### `delay`

Milliseconds before it starts. Default `0`.

### `easing`

`'linear'`, `'ease'`, `'ease-in'`, `'ease-out'`, `'ease-in-out'`, or a cubic-bezier `[x1, y1, x2, y2]`. Default `'ease'`.

The names are CSS's, written with hyphens. Native values (`timing`, `interpolate`) name the same curves in camelCase
(`'easeInOut'`).

### `properties`

Any of `'opacity'`, `'backgroundColor'`, `'borderColor'`, `'borderRadius'`, `'transform'`, `'color'`, `'layout'`, `'all'`. Default all of them.
`'layout'` is the frame, and the sizes of a `Text`.

## How it behaves

- A change during an animation starts from where the view is now, so nothing jumps.
- The first commit that has `transition` doesn't animate: there is no earlier value yet.
- Sizes can be `'auto'`: `height: open ? 'auto' : 0` animates to the height the content needs, so an
  accordion needs no measuring. Add `overflow: 'hidden'` so the content is clipped while it opens.
- Views the change pushes move with it, with the same timing: the view's siblings, its parent, and
  the siblings of each view above it. Its own children take their new layout at once.
- A `transform` animates when the old and new lists have the same operations in the same order;
  otherwise it changes at once. Colors from `PlatformColor` change at once.
- A `Text`'s `color` animates when the `transition` is on that `Text` (a nested `Text` changes at
  once). Each frame lays out the text again on the renderer thread, as `Animated` does for text, so
  keep it to a few labels rather than every row of a list.
- A `Text`'s sizes move with the `'layout'` timing, on that `Text` or on one the change pushes. Each part of a text with
  nested `Text`s moves between its own two sizes. When the words change too, the new text scales from the old font size.
  Each frame lays out that text again on the UI thread, so keep it to a few labels as well.
- A `transition` value with a mistake logs an error in development naming the component, the file
  and line, and the bad part. Loom then uses the default for that part.
