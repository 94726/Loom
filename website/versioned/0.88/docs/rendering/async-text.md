# Asynchronous text

Drawing text is one of the most expensive things the main thread does on iOS: React Native lays
out and rasterizes every paragraph in `drawRect:` on the main thread, every time its text changes.
Loom moves that work to a background queue in the common case, and keeps it on the main thread
where moving it would show.

## iOS

### What draws where

| A paragraph…                                                                           | Drawn                                 | What you see                              |
| -------------------------------------------------------------------------------------- | ------------------------------------- | ----------------------------------------- |
| changes its text but keeps its size (a label, a counter, a row's content)              | in the background                     | the new text, a frame later      |
| appears for the first time                                                             | in the background                     | the text, a frame after the view |
| changes size (new text that is longer or wraps differently, LayoutAnimation, resizing) | on the main thread, in the same frame | exactly what React Native draws           |
| is selectable, has a pressed link, or contains inline views                            | on the main thread                    | exactly what React Native draws           |
| is redrawn by UIKit (trait or display-scale change)                                    | on the main thread                    | exactly what React Native draws           |

Transform and opacity animations never redraw text, so they are unaffected.

The previous drawing stays on screen until the new one is ready, and it is only kept while the
view still has the size it was drawn for, so text is never shown stretched, clipped or out of
place. Background drawings use an 8-bit bitmap unless the text uses a color outside sRGB
(Display P3), matching what UIKit's own backing stores do.

### Cost

Moving the drawing off the main thread cuts main-thread time when many labels change at once.

### Switching it off

Asynchronous text is on with the Loom renderer. `Loom.asyncText` switches it while the app runs. Three switches, read once at launch from
`NSUserDefaults` (so they also work as launch arguments):

- **`LoomAsyncText`** (default `YES`): `NO` draws all text synchronously, as React Native does.
- **`LoomAsyncTextFirstDraw`** (default `YES`): `NO` draws a paragraph's first appearance synchronously, so text never appears a frame after its view.
- **`LoomAsyncTextResize`** (default `YES`): `NO` redraws a one-off resize synchronously.

```bash
# launch arguments, e.g. in an Xcode scheme
-LoomAsyncText NO
-LoomAsyncTextFirstDraw NO
```

```swift
// or from the app, before React Native starts
UserDefaults.standard.set(false, forKey: "LoomAsyncTextFirstDraw")
```

## Android

On Android (10 and later) a paragraph's text is recorded into a `RenderNode` on a background thread,
from the layout Loom already prepared off the main thread; the view then draws that recording with
one call instead of recording every glyph run on the main thread.

| A paragraph…                                                       | Drawn                                        |
| ------------------------------------------------------------------ | -------------------------------------------- |
| appears, changes its text, or changes size                         | in the background, shown in the same frame   |
| is selectable, has clickable spans, or spans that draw themselves  | on the main thread                           |

The recording starts when the view gets its text, well before it draws. A frame that comes before
it ends waits only for what is left of it, so every frame shows the text the view was given, as
React Native draws it.

It has no release switch: `adb shell setprop debug.loom.async_text 0` turns it off in a debug build (read at launch).
