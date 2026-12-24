# Text

Text is the most expensive thing a renderer lays out, and Loom keeps it off the UI thread wherever the
platform allows. This page covers how the core asks a host for text, where measurement runs, and how iOS
and Android paint text.

## Text services

The core never talks to a text engine directly. A host returns a `LoomTextServices` from
`LoomHost::textServices()`, and the core resolves it once and calls it directly. The minimum is
`measureText`. Everything else is an optional capability whose default means "not supported":

- **`parseTextAttributes`**: a host with its own props parser.
- **`prepareText` and `prepareTextForMount`**: a reusable host layout. A host that draws from the
  prepared layout sets `LoomPlatformTraits::hasPreparedTextLayout`, and the same layout that was measured
  is drawn, with no second layout pass.
- **`canMeasureOnWorker`**: measurement off the UI thread.

A host that has React Native's `TextLayoutManager` and nothing else uses
`LoomTextLayoutManagerServices`, which implements the minimum and the default attribute parser on top of
it. That is how iOS and Android plug in; a desktop host can bring its own engine.

## Measurement on the worker

Yoga asks for a paragraph's size during layout, which runs on the worker. The worker measures through
text services, and the result carries the platform's layout when the host prepares one, plus where each
inline view's placeholder landed (and whether `numberOfLines` cut it off).

The text a host view needs goes out as a state update: the string is shared, never copied, so the update
moves through the worker's queue and the scheduler for the cost of a pointer. Text attributes are shared
between nodes, and `LoomPerformance.memoryCounters()` reports how many the renderer holds.

`measureText` from JavaScript uses the same services, synchronously, so its result is the size a mounted
`Text` gets.

## Painting on iOS

iOS paints text in `drawRect:` on the main thread, from the layout made off the main thread. A frame
that has used up its budget when a paragraph asks to be painted leaves it to the start of the next frame,
keeping the previous drawing until then; an animating size change, selectable text, pressed links and
inline views are painted in the same frame.

In such a frame, a paragraph more than half a screen away from the screen is mounted without a drawing, so
a long document shows its first paragraphs without painting the whole text, and does not hold a bitmap of
every paragraph. It is painted when it comes near the screen. A ScrollView looks for such paragraphs as it
scrolls, and the end of a run loop turn does for anything else that moves; positions are kept per
ScrollView, so a look costs one coordinate conversion for each. A picture of a view
(`drawViewHierarchyInRect:`, `snapshotViewAfterScreenUpdates:` or `renderInContext:`) paints what is missing
in it first.

## Painting on Android

A paragraph's view draws the layout the worker already prepared, on the main thread, with no second layout
pass. See [Asynchronous text](/docs/rendering/async-text).

## Color transitions

A Text's `color` under `transition` animates through text attributes rather than paint; see
[Transitions](/architecture/transitions#text-color).

Code: `react/renderer/loom/text/` (`LoomTextServices.h`, `LoomTextLayoutManagerServices.h`,
`LoomTextMeasurement.h`).
