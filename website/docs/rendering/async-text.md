# Asynchronous text

What is asynchronous is the work before the pixels. On iOS, paragraph text is measured and laid out off
the main thread. On Android it is also recorded off the main thread.

## iOS

UIKit paints the text on the main thread, as in React Native. A frame that has already spent its time
when text asks to be painted leaves the painting to the next frame, so it does not make the frame that
mounts the text late; the previous text stays up until then. A size change that is animating, selectable
text, pressed links and inline views are always painted in the same frame.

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
