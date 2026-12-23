---
aside: false
---

# Animated

On Loom, every `Animated` animation runs natively, with no JavaScript per frame. An animation written with
`useNativeDriver: false` runs the same way as one written with `true`.

```tsx
// Runs natively on Loom, frame by frame, without JavaScript.
Animated.timing(width, {toValue: 240, duration: 300, useNativeDriver: false}).start();
```

::: tip Think of a player piano
With the JS driver, someone sits at the piano and presses every key, every frame. With the native
driver, the music is punched onto a roll once and the piano plays it alone. On Loom every
`Animated` animation gets a roll, whatever the app asked for. Your JavaScript is free while it
plays.
:::

How it works and what a frame costs are in [Animated on Loom](/architecture/animated).

## Values set from JavaScript

`setValue`, a `PanResponder` drag and a JS-driven `Animated.event` write values from JavaScript.
The first such write moves the view's part of the graph to native. That write and every later one
are applied natively, with no React render of the component.

```tsx
const pan = useRef(new Animated.Value(0)).current;
const responder = PanResponder.create({
  onMoveShouldSetPanResponder: () => true,
  // A plain function: works on any component. The view still moves natively.
  onPanResponderMove: Animated.event([null, {dx: pan}], {useNativeDriver: false}),
  onPanResponderRelease: () => Animated.spring(pan, {toValue: 0, useNativeDriver: false}).start(),
});
```

`Animated.event` keeps the driver it asks for:

- `useNativeDriver: false` makes a function. It works on any component (`ScrollView`, `FlatList`, a
  `PanResponder`).
- `useNativeDriver: true` is read natively, with no JavaScript per event. It needs an `Animated`
  component (`Animated.ScrollView`).

## Any view

An `Animated` value works in the props and style of any view, not only `Animated.View`: a plain
`View`, an `Image`, a library's native component. It animates natively in the same way.

```tsx
const spin = useRef(new Animated.Value(0)).current;
const rotate = spin.interpolate({inputRange: [0, 1], outputRange: ['0deg', '360deg']});

<View style={{transform: [{rotate}]}} />
```

A component that checks or converts the prop in JavaScript first, such as `Text`'s `numberOfLines`,
still needs a plain value. This needs the Loom JS renderer.

## Reading where a value is

`value.stopAnimation(callback)` stops the animation and passes the callback the value native had reached, so it is where the view stopped, even for an animation that ran with `useNativeDriver: true`:

```tsx
x.stopAnimation(where => {
  // where the view stopped
});
```

`setValue(v)` stops a running animation and native applies the write on its next frame. Interpolations and other derived values read through their inputs. A value you only show needs no read: bind it to a style and native follows it.

## What runs in JavaScript

`addListener` callbacks are asynchronous, as with React Native's native driver: native sends
each frame's value to JavaScript as an event. A listener can still set state or read the value.
An animation's finish callback and `stopAnimation(callback)` get the exact value from native.

`Animated.loop(...).start(callback)` calls `callback` when the last iteration ends. React Native
skips that callback for a native loop; Loom calls it.

A component that reads an animated value in its own render, rather than passing it to a view
prop, renders with the new value as it does on React Native.
