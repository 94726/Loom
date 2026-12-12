---
aside: false
---

# Adding props and style keys

A library can add a prop to React Native's own components, or a key to the style object, and say what it does. A `css` prop on every `View`, a `glow` style key, a `marginX` shorthand: none of them needs a change to Loom or to React Native. An app can use the JavaScript form for its own shorthands. This needs `LOOM_API_VERSION >= 1`.

A prop is defined once in JavaScript, so React passes it on, and can be expanded there with no native code. When it has to react to the window, animate, or run on many views, the same prop is defined natively too, with the [Loom API](/docs/libraries/loom-api). Native is the recommended place for anything past a shorthand.

## In JavaScript

```js
import {defineProp, defineStyle} from 'react-native-loom';

// <View css={{bg: 'tomato', pad: 12}} />
defineProp('css', {
  on: 'host',
  expand: css => ({backgroundColor: css.bg, padding: css.pad}),
});

// style={{size: 40}} stands for width and height
defineStyle('size', {expand: size => ({width: size, height: size})});
```

`expand` returns the props and style keys the value stands for. Loom writes them in place of the prop, sends only what changed, and resets a key the expansion stops emitting. The result is cached by the value, so an unchanged `css` object costs nothing on the next render. Return `null` for nothing.

The keys an expansion emits take part in everything a style key does: transitions, `when`, state styles and native values.

### What the options do

#### `on`

Where the prop exists: `'host'` (every host component, the default), `'View'`, `'Text'`, `'Image'`, `'ScrollView'`, `'TextInput'`, a host type name, or a list of them. A style key is shared by every component.

#### `process`

React Native's attribute `process`: the value is converted before it is sent (for example `processColor`).

#### `diff`

React Native's attribute `diff`: whether an object value changed.

#### `expand`

`(value, env) => object | null`. `env` has `colorScheme`, `fontScale` and `window`, each read when asked for. An expansion that reads `env` runs again only when React renders the view, so give it `cache: false`; a native expansion (below) follows the window by itself.

#### `cache`

False when `expand` reads anything but its value. The default is true.

#### `takesOver`

Defining a name twice throws, naming it. A definition with `takesOver: true` takes the prop over instead. The app that installed both libraries owns that choice; the later definition wins.

A JavaScript expansion sits under the props the element sets itself: a view whose `css` expands to a padding of 12 and whose `style` sets a padding of 4 is padded by 4.

## Natively

A native definition of the same prop works on typed values, runs on the commit thread before layout, and can sit over the element's own props. It is written with the [Loom API](/docs/libraries/loom-api).

## Types

A prop is typed by the registries `react-native-loom` exports, which the opt-in `react-native-loom/props` merges into React Native's own interfaces once:

```ts
// acme-css/types.d.ts
import 'react-native-loom/props';

declare module 'react-native-loom' {
  interface LoomHostProps {
    css?: {bg?: string; pad?: number};
  }
  interface LoomStyle {
    size?: number;
  }
}
```

An app that installs the library sees `css` on every component and `size` in every style object, with no edit to React Native's types. The registries are `LoomHostProps` (every component), `LoomViewProps`, `LoomTextProps`, `LoomImageProps`, `LoomScrollViewProps`, `LoomTextInputProps`, and `LoomStyle`, `LoomViewStyle`, `LoomTextStyle` and `LoomImageStyle` for style keys.

## Without Loom

`defineProp` and `defineStyle` need the Loom renderer; on stock React Native they throw a `TypeError`. A library that supports both guards them the way it guards native Loom code (see [Detect Loom and build](/docs/libraries/setup)).
