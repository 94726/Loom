# Keeping JavaScript fast

The work that makes a frame late is the same in both modes: a piece of JavaScript that runs longer than the frame allows. On the main thread it makes frames late (jank); on a background thread it makes content stale. See [Choosing a mode](/docs/start/modes).

## In main-thread mode

The rule is the one native developers follow: **no single piece of main-thread work longer
than a few milliseconds.** Total JavaScript time matters less than the longest uninterrupted
stretch.

### Make large updates non-urgent

Keep the urgent part of an interaction tiny and put the rest in a transition, which Loom
slices around frames:

```tsx
import {startTransition} from 'react';

function onFilterChange(query: string) {
  setQuery(query); // urgent and small: the input updates this frame
  startTransition(() => {
    setResults(filter(allItems, query)); // large: rendered in slices
  });
}
```

For values derived during render, `useDeferredValue` does the same without restructuring:

```tsx
const deferredQuery = useDeferredValue(query);
const results = useMemo(() => filter(allItems, deferredQuery), [deferredQuery]);
```

Avoid `flushSync`: it turns a sliceable update into an urgent one.

### Move heavy JavaScript to a worker

Parsing large JSON, sorting or searching big lists, crypto, diffing data, image or text
processing: none of it needs the UI. Run it in a JavaScript worker with
[`@ammarahmed/react-native-workers`](https://www.npmjs.com/package/@ammarahmed/react-native-workers)
and send back only the result:

<FrameTimeline name="main-workers" />

Messages between threads are copied, so send compact inputs and results rather than
streaming large objects back and forth every frame, and keep a few long-lived workers rather
than starting one per task.

### Split long loops yourself

If work must run in the main JavaScript runtime, process it in chunks and give the thread
back between them:

```ts
async function processInChunks<T>(
  items: T[],
  work: (item: T) => void,
  budgetMs = 4,
) {
  let i = 0;
  while (i < items.length) {
    const start = performance.now();
    while (i < items.length && performance.now() - start < budgetMs) {
      work(items[i++]);
    }
    await new Promise<void>(resolve => setTimeout(resolve, 0)); // let a frame draw
  }
}
```

### Keep list items cheap

LoomList keeps rows cheap for you: it recycles cells and measures off the JavaScript thread ([Why LoomList](/docs/lists/)). With any list, the rules below hold.

Lists are where main-thread mode is tested hardest, because new rows render while the user
scrolls.

- Memoize row components (`React.memo`) and keep `renderItem` free of heavy computation:
  prepare the data before it reaches the list.
- Give rows a fixed or known size (`getItemLayout`, or a list like FlashList with size
  estimates) so the list doesn't measure as it goes.
- Render ahead of the viewport (`windowSize`, FlashList's `drawDistance`) so rows are ready
  before they scroll in, the way native lists prefetch cells.
- FlatList, SectionList and VirtualizedList keep a smaller window by default: nine screens
  instead of 21. Most of the extra screens sit in the direction the list last scrolled, and a
  fast fling renders further ahead, so fewer rows stay mounted and the rows ahead are ready.
  `windowSize` still sets the window at rest; a fling adds rows ahead of it, and they are
  unmounted once they fall out of the window.
- Use stable keys so React updates rows instead of recreating them.

### Animate without JavaScript per frame

A JavaScript callback on every frame shares the main thread with everything else. Run
animations on the UI runtime with Reanimated (see [Reanimated](/docs/motion/reanimated)) or with the
native driver. In main-thread mode a plain `setState` is as fast as `setNativeProps`
([Instant updates](/docs/rendering/instant-updates)), but per-frame animation still belongs off the
JavaScript path.

### Measure in release

Debug builds run JavaScript several times slower, which is why the jank reporter's default
budget is 50 ms. Use it to find the slowest tasks, then confirm in a release build: a 40 ms
debug render is often under a frame in release.

## In background mode

Loom already takes layout, text and diffing off the JS thread (see
[Background mode](/docs/start/modes#background-mode)), so what is left there is your own JavaScript. The work
that causes jank on the main thread causes stale content here, so most of the tricks above apply too.
Specific to background mode:

- **Render lists further ahead.** A larger `windowSize` or `drawDistance` gives the JS thread
  time to fill rows before they scroll in. Placeholders or skeleton rows hide what is still
  missing.
- **Use `setNativeProps` or Reanimated for latency-critical visuals.** They skip the trip
  through the JS thread, so a press highlight or drag follows the finger in the same frame.
- **Keep the JS thread free during gestures.** A long task on the JS thread delays every
  touch handler and every commit behind it, even though the screen keeps moving.
