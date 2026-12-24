# Asynchronous text

What is asynchronous is the work before the pixels: paragraph text is measured and laid out off the main
thread, and painted on it.

## iOS

UIKit paints the text on the main thread, as in React Native. A frame that has already spent its time
when text asks to be painted leaves the painting to the next frame, so it does not make the frame that
mounts the text late; the previous text stays up until then. A size change that is animating, selectable
text, pressed links and inline views are always painted in the same frame.

Text far from the screen does not delay the text on it. When a frame is short of time, paragraphs more than
half a screen away are painted only when they come near, so a long document opens sooner and uses memory for
the part that has been near the screen, not for all of it. A picture of a whole view, taken by a screenshot
library, still has all of its text.

## Android

A paragraph is laid out off the main thread. The view draws that layout on the main thread, as React Native
does.
