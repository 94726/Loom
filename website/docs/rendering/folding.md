---
aside: false
---

# Folding

Folding compiles each tree of `View` and `Text` elements in your components into one block, so React
reconciles one fiber for the tree instead of one per element. Read this page to turn it on and to
see which trees fold.

## Turn it on

Folding needs two things.

1. The Babel plugin, in `babel.config.js`:

   ```js
   module.exports = {
     presets: ['module:@react-native/babel-preset'],
     plugins: ['react-native-loom/babel'],
   };
   ```

   The plugin has the features `reactive`, `listBind`, `fold`, `signals` and `paint`, all on by default
   ([The compiler](/docs/state/compiler)).

2. The Loom JS renderer. Folding is on by default; turn it off with `jsFold` ([Settings](/reference/settings#jsfold)).

Under the Fabric renderer, or with `jsFold` off, the compiled code builds the same elements your JSX
would have, so the same bundle runs everywhere.

## What it does to your code

```tsx
// What you write
export function Card({title, count, footer}) {
  return (
    <View style={{padding: 12}}>
      <Text style={{fontWeight: 'bold'}}>{title}</Text>
      <Text>{count} items</Text>
      {footer}
    </View>
  );
}
```

```js
// What the plugin emits (production build, trimmed)
const _loomD1 = _loom.define([          // module scope: the tree's shape and static props, built once
  'RCTView', {style: {padding: 12}}, [
    ['RCTText', {style: {fontWeight: 'bold'}}, [_loom.x(0)]],   // slot 0: title
    ['RCTText', {}, [_loom.x(1), ' items']],                    // slot 1: count
    _loom.h(0),                                                 // hole 0: footer
  ]]);

export function Card({title, count, footer}) {
  return _loom.block(_loomD1, undefined, [title, count], [footer]);
}
```

React now reconciles one fiber for the three views instead of three. When `count` changes, the
block writes that one text and nothing else. `footer` is whatever the parent passed, so it stays a
normal React child.

## What folds

A tree is JSX rooted at a host element (`View`, `Text` or `Pressable` imported from `react-native`, or a
native component the plugin can see), whose children are more `View`, `Text`, `Pressable` and native
components. A tree with at least two such nodes becomes one block. Static props are baked into the block, and dynamic
values become slots, updated directly.

Other children stay as they were: a component with children, a fragment or any expression becomes a
hole in the block, rendered by React as before. Components inside the tree stay ordinary fibers.

A tree stays unfolded when the plugin can't decide it. For example:

```tsx
<View {...rest}><Text>a</Text></View>     // spread props: unfolded
<View>hello<Text>a</Text></View>          // a string child of a View: unfolded
```

The full list:

- a spread prop;
- props that `View` rewrites itself (`aria-*`, `id`, `tabIndex`, `accessibilityState` and similar);
- props `Text` handles itself (accessibility, press handlers, selection);
- a string child of a `View`;
- a `key` below the root;
- a file whose `View` and `Text` the Unistyles Babel plugin replaces, when the Unistyles version has no Loom adapter (every file under its `root`, a file that imports `react-native-unistyles`, and the paths and imports it is given): it carries no block descriptors;
- a file whose elements another library creates, through a JSX import source other than React's (NativeWind 4, Emotion) or a JSX pragma;
- the elements around a component that React keeps when one tree replaces another: two branches of a conditional, or two returns of a component, with the same component at the same position under the same elements (`wide ? <View style={a}><TextInput /></View> : <View style={b}><TextInput /></View>`). The `View`s stay elements, so the input keeps its state; what is beside them folds. Give the branches different `key`s to fold both, when the state should reset;
- an element handed to another component (as its children or a prop), returned from a render function, stored in a variable or an object, or passed to a function: it stays the real element, so a library that reads or clones it sees what React Native gives it, and its own children still fold. React Native's own components that never read their children (`View`, `ScrollView`, the list components, `Pressable`, the `Animated` components and the like) are the exception: what they are handed folds;
- a tree whose `View` or `Text` is another module's component, unless that component has a `loomHost` (Unistyles and Uniwind through Loom's adapters, see [Supporting Loom](/docs/libraries/wrapping-view-text)): it renders unfolded with that component.

In development each unfolded tree is reported with the reason and its file and line.

Folding applies whether a component uses React state or Loom state.

## Pressable

A `Pressable` in a tree folds into the block as the `View` it renders, so a list row rooted at a
`Pressable` is one block:

```tsx
function Row({item, onPress}) {
  return (
    <Pressable onPress={() => onPress(item.id)} style={({pressed}) => [styles.row, pressed && styles.pressed]}>
      <Text style={styles.title}>{item.title}</Text>
      <Text style={styles.body}>{item.body}</Text>
    </Pressable>
  );
}
```

The block keeps the press handling `Pressable` has: the same press, long press, hover and focus
callbacks, accessibility props and `ref`. A `style` function is called again when the press starts
and ends, and the new style is written without a render.

A `Pressable` stays unfolded with `android_ripple`, `testOnly_pressed`, a `children` prop or a child
expression that may be a function (a bare variable such as `{children}`). Elements, lists of them
(`.map`) and conditionals between them fold. In development, a folded `Pressable` does not show the
Pressability debug overlay.
