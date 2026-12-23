---
outline: [2, 3]
---

# Motion

The style keys and functions that animate natively. Style keys need the
[`react-native-loom/props` types](/reference/build-tools#prop-types) to type-check.

## transition style

Guide: [Animating style changes](/docs/motion/style-transitions).

### `transition`

Changes to `opacity`, `backgroundColor`, `borderRadius`, `borderColor`, `transform`, a Text's `color` and
the view's layout frame animate natively from the value on screen to the new one, `height: 'auto'`
included. A number is the duration in milliseconds. An array gives properties different timings: each
property takes the first entry that names it. `0` applies changes at once; inside a state style it times
entering that state.

<p class="api-meta"><code>number | LoomTransitionTiming | ReadonlyArray&lt;LoomTransitionTiming&gt;</code> · View styles</p>

```tsx
<View style={{height: open ? 'auto' : 0, overflow: 'hidden', transition: 300}} />
```

### `duration`

Milliseconds.

<p class="api-meta"><code>number</code> · default <code>250</code></p>

### `delay`

Milliseconds before it starts.

<p class="api-meta"><code>number</code> · default <code>0</code></p>

### `easing`

A CSS easing name or a cubic-bezier.

<p class="api-meta"><code>&#x27;linear&#x27; | &#x27;ease&#x27; | &#x27;ease-in&#x27; | &#x27;ease-out&#x27; | &#x27;ease-in-out&#x27; | [x1, y1, x2, y2]</code> · default <code>&#x27;ease&#x27;</code></p>

### `properties`

What animates. `'layout'` is the frame: position and size.

<p class="api-meta"><code>Array&lt;&#x27;all&#x27; | &#x27;layout&#x27; | &#x27;opacity&#x27; | &#x27;backgroundColor&#x27; | &#x27;borderRadius&#x27; | &#x27;borderColor&#x27; | &#x27;transform&#x27; | &#x27;color&#x27;&gt;</code> · default all</p>

## State styles

Keys a style object may hold, applied natively while the view is in that state, with no React render.
`transition` animates them. A state's style may set any key the view takes (a Text's `color`, an Image's
`tintColor`). Guide: [Interaction states](/docs/motion/interaction-states).

```tsx
<Pressable style={{backgroundColor: '#eee', ':pressed': {backgroundColor: '#ddd'}, transition: 120}} />
```

### `':pressed'`

Touch down on the view or a child, released like `Pressable`.

### `':focused'`

The input has focus.

<p class="api-meta">TextInput</p>

### `':focusWithin'`

A descendant has focus.

### `':hovered'`

A pointer is over the view.

### `':disabled'`

`accessibilityState.disabled` or `aria-disabled`; on a TextInput, also `editable={false}`.

### `':selected'`

`accessibilityState.selected` or `aria-selected`.

### `':checked'`

`accessibilityState.checked` or `aria-checked`.

### `':placeholderShown'`

The input is empty.

<p class="api-meta">TextInput</p>

### `':stuck'`

A `position: 'sticky'` view while it is pinned.

## View transitions

Guide: [View transitions](/docs/motion/view-transitions).

### `<ViewTransition>`

React's `ViewTransition` animates natively in the commit's frame: enter, exit, update and shared
elements (`name`). Its `enter`, `exit`, `update` and `share` props take a class name.

<p class="api-meta">from <code>react</code></p>

### `registerViewTransitionClass`

Gives a class its timing. Unregistered classes use 250 ms `'ease'`, and `'none'` turns the animation
off. The name is one word other than `'none'` and `'auto'`. Throws a `TypeError` for an invalid name or
timing.

<p class="api-meta"><code>registerViewTransitionClass(name: string, timing: &#123;duration?, delay?, easing?&#125;): void</code></p>

```tsx
import {registerViewTransitionClass} from '@react-native-loom/transitions';

registerViewTransitionClass('slow', {duration: 600, easing: 'ease-in-out'});

<ViewTransition update="slow">
  <Card />
</ViewTransition>
```

`duration` and `delay` are milliseconds (defaults 250 and 0); `easing` takes the same values as in
`transition`.

## Paint and warp

The `paint` and `warp` props come with the [`@react-native-loom/paint`](/reference/settings#feature-packages) package. They and the helpers that build them are documented with their guides, one
heading for each shape, option and effect.

### `paint`

Draws shapes, gradients and text behind and in front of a view's children, on `View`, `Text`,
`ScrollView` and `TextInput`. Guide: [Drawing with paint](/docs/motion/paint).

### `warp`

Distorts a view and its children on the GPU: `warp.ripple`, `warp.wave`, `warp.pinch` and the other
effects, and `warp.curl`, which peels the view back. Guide: [Warping views](/docs/motion/warp).

### `taps`

One entry per touch-down on the `View` that holds the paint: the last 8, newest first, for a second. Draw them with `each`. The touch is only observed: the view's children and handlers work as before. Guide: [Ripples and trails](/docs/motion/paint-interaction#ripples-and-trails-taps-and-trail).

<p class="api-meta"><code>taps: LoomPaintEntries</code></p>

### `trail`

The finger's recent positions on that `View`: the last 48, newest first, for a second.

<p class="api-meta"><code>trail: LoomPaintEntries</code></p>

### `clock`

Seconds since the view first drew. A paint that reads it redraws every frame.

<p class="api-meta"><code>clock: LoomNativeValue</code></p>

### `size`

The width and height of the view being drawn, as `size.w` and `size.h`.

<p class="api-meta"><code>size: &#123;w: LoomNativeValue; h: LoomNativeValue&#125;</code></p>

### `noise`

From `react-native-loom`. Smooth noise from -1 to 1 of one number or two, computed on the UI thread: `noise(clock.multiply(0.8))`.

<p class="api-meta"><code>noise(x, y?): LoomNativeValue</code></p>

### `toImage`

Renders a `paint` to an image file, bleed included, and resolves with its `uri`, `width` and `height`. Moving numbers are saved as they are at that moment. The file is written to the app's cache directory (`loom-paint` inside the iOS Caches folder; the Android cache directory) and Loom does not delete it: move or delete it when you are done.

<p class="api-meta"><code>toImage(paint, &#123;width, height, scale?, format?: 'png' | 'jpeg', quality?&#125;): Promise&lt;LoomImage&gt;</code></p>

## Motion sensors

From the [`@react-native-loom/motion`](/reference/settings#feature-packages) package.

### `useMotionSource`

The device's motion, read on the UI thread with no JavaScript per sample: `gravity` and `rotation` (each with `x`, `y`, `z`; gravity in g, rotation in rad/s) and `shake` (0 at rest, above 1 for a hard shake, falling back within a second). The sensors run only while something reads them. Guide: [Tilt and shake](/docs/motion/paint-interaction#tilt-and-shake-usemotionsource).

<p class="api-meta"><code>useMotionSource(): LoomMotionSource</code></p>

## Types

- **`LoomTransition`**: `number | LoomTransitionTiming | ReadonlyArray<LoomTransitionTiming>`.
- **`LoomTransitionTiming`**: `{duration?, delay?, easing?, properties?}`.
- **`LoomStateStyles`**: the state keys, each an optional `LoomStateStyle`.
- **`LoomStateStyle`**: a Text or Image style.
