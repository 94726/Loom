---
aside: false
---

# Drawing with paint

`paint` lets you draw on a `View`: cards with gradients, glows, charts, small animations, anything made
of shapes. You describe the picture as a list of shapes, and Loom draws it natively on iOS and Android.
Install the [`@react-native-loom/paint`](/reference/settings#feature-packages) package to use it; the picture is the same on both platforms.

## Install

Add the package next to `react-native-loom`:

```sh
npm install @react-native-loom/paint
```

It is a native module like any other: autolinking adds it on iOS (CocoaPods and Swift Package Manager) and Android. Run `npx pod-install` if the app uses CocoaPods, and rebuild the app.

## Your first drawing

```tsx
import {View} from 'react-native';
import {paint, roundRect} from '@react-native-loom/paint';

const card = paint(({w, h}) => [
  roundRect({w, h, radius: 20, fill: '#4f7cff'}),
]);

export function Card() {
  return <View style={{width: 300, height: 180}} paint={card} />;
}
```

That is a blue rounded card. Three things to notice:

- `paint` takes a function and returns the drawing. Put it on a `View` with the `paint` prop.
- `w` and `h` are the width and height of the view, so the shape always fills it.
- The function returns a list. Shapes are drawn in order, so later ones sit on top of earlier ones.

## Add a gradient and a glow

```tsx
import {View} from 'react-native';
import {bleed, linear, paint, roundRect} from '@react-native-loom/paint';

const card = paint(({w, h}) => [
  bleed(32),
  roundRect({
    w,
    h,
    radius: 20,
    fill: linear([0, 0], [w, h], ['#4f7cff', '#2b55e6']),
    shadow: {color: '#4f7cff', blur: 28},
  }),
]);

export function GlowCard() {
  return <View style={{width: 300, height: 180}} paint={card} />;
}
```

- `fill` takes a color, or a gradient like `linear`. This one runs from the top left to the bottom right.
- `shadow` draws a soft shadow under the shape. With no offset it looks like a glow.
- `bleed(32)` lets the drawing go 32 points past the edge of the view. Without it, the glow would be cut
  off at the edge of the box.

## Make it react to your finger

```tsx
import {View} from 'react-native';
import {useGestureSource} from 'react-native-loom';
import {circle, paint} from '@react-native-loom/paint';

export function Follow() {
  const gesture = useGestureSource();
  const dot = paint(() => [circle({x: gesture.focalX, y: gesture.focalY, radius: 24, fill: '#ef476f'})]);
  return <View onTouchStart={gesture} style={{width: 300, height: 300, backgroundColor: '#eee'}} paint={dot} />;
}
```

A red dot follows your finger. The view gives its touches to the source in `onTouchStart`. `gesture.focalX` and `gesture.focalY` are native values: they change on their own as
you drag, and the dot follows them without your component re-rendering. [Making paint
move](/docs/motion/paint-interaction) explains native values, the clock and more.

## How it works, in plain words

- The function you give `paint` runs once per render and returns a list of shapes. It does not run on
  every frame.
- Anything that should change over time is a native value inside the list. Loom updates those
  natively every frame, so animations stay smooth even when JavaScript is busy.
- The drawing sits behind the view's children. Put shapes in `above([...])` to draw them in front.
- Painting does not change the view's layout, its touches or its accessibility.
- A view without `paint` costs nothing extra.

## Where you can use it

`paint` works on `View`, `Text`, `ScrollView` and `TextInput`. On a `Text` or `TextInput` the drawing is
behind and in front of the text. On a `ScrollView` it stays fixed to the box while the content scrolls.

::: tip TypeScript
These types are opt-in: add Loom's `tsconfig.json` entry ([Prop types](/reference/build-tools#prop-types)).
:::

## Where to go next

- [Shapes and text](/docs/motion/paint-shapes): everything you can draw.
- [Colors, gradients and shadows](/docs/motion/paint-style): fills, outlines, gradients, grouping and glow.
- [Making paint move](/docs/motion/paint-interaction): the clock, touch, taps, pressing shapes and device motion.
- [3D effects](/docs/motion/paint-3d): tilt, flip and peel.
- [SVG](/docs/motion/paint-svg): draw an SVG file and animate its parts.
- [Good to know](/docs/motion/paint-more): speed, limits and saving a picture.
