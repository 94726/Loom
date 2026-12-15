# Choosing a mode

Loom runs your JavaScript in one of two places: on a **background JS thread** of its own (the
default), or on the **main thread**, the thread that handles touches and draws the screen. Both use the
Loom renderer and run the same JavaScript. The choice decides one thing: what the user sees
when your JavaScript is slower than a frame.

## The short version

|                                                          | Main thread (`loom.js=main`)                            | Background JS thread (`loom.js=background`)                      |
| -------------------------------------------------------- | ------------------------------------------------------- | ---------------------------------------------------------------- |
| Tap to visible change                                    | Same frame, like a native app                           | Usually one frame later                                          |
| When JavaScript is slower than a frame                   | The frame waits: **jank**                               | Frames stay on time, content is late: **stale or blank content** |
| What the screen shows                                    | Always consistent with your state                       | Can trail your state by a frame or more                          |
| Scrolling and native animations while JavaScript is busy | Pause with it                                           | Keep running                                                     |
| Layout, text measuring, diffing                          | Loom's worker thread                                    | Loom's worker thread (stock React Native: the JS thread)         |
| Large `startTransition` renders                          | Sliced around frames                                    | Run beside frames                                                |
| Large urgent renders, long handlers                      | Block frames until done                                 | Never block frames                                               |
| `setState` vs `setNativeProps`                           | Same speed                                              | `setNativeProps` is faster                                       |
| Native code calling React synchronously                  | Yes                                                     | No                                                               |
| Closest to                                               | A native app                                            | React Native's default threading                                 |

::: tip Think of a café
**Main-thread mode** is a café where the barista also takes the orders. Your coffee is made the
moment you ask, and nothing is ever out of sync. But while the barista works on a big order, the
queue doesn't move. That's a dropped frame.

**Background mode** has a cashier in front and a barista in the back. The queue always moves,
because the cashier keeps smiling and taking orders. When the back is slow, though, people stand
at the counter with an empty cup for a moment. That's stale or blank content.
:::

## Set the mode

The mode is a build-time setting, read at startup.

### Android

```properties
# android/gradle.properties
loom.js=background   # default
loom.js=main
```

### iOS

```json
// ios/Podfile.properties.json
{"loom.js": "main"}
```

Run `pod install` and rebuild.

<!--expo-->
### Expo

```json
["react-native-loom", {"js": "main"}]
```

Run `npx expo prebuild` and rebuild.
<!--/expo-->

## Switching modes

`loom.js` is read at startup, before the JavaScript thread is created, and stays fixed for the
app's lifetime; see [Settings](/reference/settings). One prebuilt Loom serves both
modes, so switching recompiles no React Native or Loom code: change `loom.js` in
`ios/Podfile.properties.json` or `android/gradle.properties`, then run `pod install` or rebuild
the app. It is a build-time setting: nothing in a built or running app can change it. Desktop and custom hosts call
`LoomHost::setJavaScriptOnUIThread()` once before the first surface starts. The same
JavaScript runs in both modes.

Background mode suits large updates and keeps scrolling smooth; main-thread mode gives the fastest
taps.

## Background mode

Background mode keeps React Native's threading, but most of what makes React Native's JS thread slow
is gone:

- **The JS thread only runs your JavaScript and React.** Reconciling commits, layout and text
  measuring run on Loom's worker thread, not on the JS thread. With Fabric they run on the JS thread,
  after every render.
- **A commit costs less JavaScript.** The [Loom JS renderer](/docs/rendering/js-renderer) sends one
  buffer per commit instead of a host call per node.
- **Results don't wait for a frame.** Events reach JavaScript as soon as they happen, and finished
  commits are posted to the main thread as messages that a pending frame can't hold back.
- **Many updates skip the JS thread.** [Loom state](/docs/state/) updates bound views without
  a render, [native values](/docs/motion/native-values) and [transitions](/docs/motion/style-transitions)
  animate on the UI thread, and [LoomList](/docs/lists/) binds recycled rows on the worker.

Slow JavaScript of your own can still show as late content, as the next sections explain, but much
less JavaScript runs per frame.

## Late frames or late content

Neither mode makes slow JavaScript free. Main-thread mode shows it as **late frames**,
background mode as **late content**. The rest of this page shows why, and how to keep
JavaScript fast enough that neither happens.

## A frame, and who waits for whom

A phone redraws the screen at a fixed rate: every 16.7 ms at 60 Hz, every 8.3 ms at 120 Hz.
Each refresh, the main thread must have finished its work (input, applying view changes) and
drawn. Work that runs past a refresh pushes that frame back.

### A tap

In main-thread mode the touch, your handler, React's render and commit, and applying the views
all happen on the main thread before the next refresh:

<FrameTimeline name="main-tap" />

In background mode the touch crosses to the JS thread, the commit is laid out, and the view
changes come back to the main thread. The main thread doesn't wait for them, so the change
usually lands one refresh later:

<FrameTimeline name="bg-tap" />

### Slow JavaScript: jank or stale content

Say an event handler, or the render it triggers, takes 30 ms: about two frames. In
main-thread mode the main thread is busy for those 30 ms and cannot draw:

<FrameTimeline name="main-long" />

The screen freezes for a frame (a dropped frame, or jank) and touches wait too. When it
draws again, everything is up to date. Native apps behave the same way when their main thread
does too much: a slow table cell drops a frame, it never shows an empty row.

In background mode the main thread is free, so it keeps drawing on time, but it can only draw
what it has:

<FrameTimeline name="bg-long" />

Scrolling, native animations and Reanimated's UI-thread animations stay smooth. But for those
frames the content is out of date: a tap's highlight shows up late, and in a list being
flung faster than JavaScript renders, rows scroll in **blank** and fill in a moment later.
Native apps almost never show blank rows; this is the price of rendering away from the
thread that draws.

Background mode is never forced to wait. Main-thread mode never shows stale content. There is
no third option that guarantees both: guaranteeing that content lands in the frame means the
frame must wait for JavaScript, and that is main-thread mode.

## What Loom does on the main thread

In main-thread mode Loom's scheduler knows when the next refresh is due:

- **Non-urgent work is sliced.** A `startTransition` or `useDeferredValue` render runs in
  slices of about 5 ms. A slice also stops early when the refresh is near, and the next slice
  starts only after the frame has drawn. A large transition lands a few frames later; no
  frame is late.

  <FrameTimeline name="main-sliced" />

- **Urgent work is never split.** Event handlers, plain `setState` outside a transition,
  `flushSync` and synchronous requests from native code run to completion, because the user is
  waiting for their result. This is where main-thread jank comes from.
- **One JavaScript function is never interrupted.** A 30 ms loop is 30 ms on the main thread,
  in any engine.
- **The renderer's own work moves off.** Loom's worker thread does layout, text measurement
  and diffing for large commits (small ones run inline, where a handoff would cost more). The
  main thread is left with your JavaScript and applying views. See
  [What is Loom?](/docs/start/what-is-loom#where-javascript-runs).
- **Debug builds report blocks.** The [jank reporter](/docs/tools/jank-reporter) names every task
  that blocked the main thread, with sampled JavaScript stacks, and shows them as `longtask`
  entries in React Native DevTools.

## Which to pick

**Background mode** (the default) for most apps. Scrolling and animations stay smooth whatever
JavaScript does, and with Loom's worker, renderer and native-driven features, content trails behind
far less than on stock React Native. It suits apps with long synchronous JavaScript they can't split
or move to a worker, and libraries that do heavy JavaScript during interactions.

**Main-thread mode** when your app should feel like a native one: taps that answer in the same
frame, content that is never stale, native components that call into React synchronously. It
asks for discipline about main-thread work, which the slicing, the workers and the jank
reporter help with. The full native-style setup is main-thread mode with heavy logic in
[JavaScript workers](/docs/start/keeping-js-fast#move-heavy-javascript-to-a-worker): the main thread only renders and applies views, the Loom worker lays out, and workers do the
rest.

How to keep JavaScript fast in either mode is in [Keeping JavaScript fast](/docs/start/keeping-js-fast).
