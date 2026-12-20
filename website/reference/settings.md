---
outline: [2, 3]
---

# Settings

```ts
import {Loom} from 'react-native-loom';

Loom.transitions = false; // a runtime setting
if (Loom.renderer === 'loom') {
  // build info, read-only
}
```

`Loom` is one object, `LoomSettings & LoomBuildInfo`. Settings are read and written while the app runs,
and a change applies to work that starts afterwards: the next text draw, the next commit. Under stock
React Native, `renderer` is `'fabric'`, settings report their defaults, and writes do nothing (with a
development warning).

How a setting is set at startup per platform is under [Resolution order](#resolution-order); build-time tuning is on [Advanced and tuning](/reference/configuration).

## Build switches

Three build switches, set per platform ([Android and iOS](/reference/configuration#android)). They have the same names and meaning on both.

### `loom.renderer`

Loom's renderer, or plain React Native (Fabric). With `false` the app uses React Native's own artifacts and no Loom code.

<p class="api-meta"><code>true</code> (default), <code>false</code></p>

### `loom.js`

JavaScript on its own thread, or on the main thread. Decided at app startup; the Loom binaries are the same for both. See [Choosing a mode](/docs/start/modes).

<p class="api-meta"><code>background</code> (default), <code>main</code></p>

### `loom.compileFromSource`

Build Loom from source instead of taking its prebuilt core. Unset, the build takes the prebuilt when one is published
for the installed Loom version, and builds from source when none is, or when `react-native-loom` is linked into the app
(`file:`, a workspace). `true` always builds from source; `false` requires the prebuilt and fails without it. On iOS
the environment variable `LOOM_COMPILE_FROM_SOURCE` works too.

<p class="api-meta"><code>true</code>, <code>false</code>, unset (default)</p>

## Feature packages

Signals, native values and layout are always built in. The optional features are packages the app installs next to
`react-native-loom`. Each declares the Loom releases it supports as a peer range, and `loom materialize` stops with an error naming both versions when they don't fit. A package that is not installed is not compiled into the app, and its
JavaScript is not in the bundle:

```sh
npm install @react-native-loom/list @react-native-loom/paint @react-native-loom/transitions @react-native-loom/startup
```

Install each one from its own guide, which says what to run next. A feature whose package is missing logs a warning once, naming the package, and does nothing (a `LoomList` renders nothing). Rebuild the native app after installing or removing a package, and install it in the app's own `package.json`, also in a monorepo.

### `@react-native-loom/list`

`LoomList` and its native cell binding.

### `@react-native-loom/paint`

`paint` drawings, `warp`, SVG and the touch and motion sources.

### `@react-native-loom/transitions`

The `transition` style and `<ViewTransition>`, animated natively. Without it a view's style changes apply at once and
`<ViewTransition>` boundaries do not animate. `LayoutAnimation` is part of Loom and needs no package.

### `@react-native-loom/startup`

Launch snapshots, the snapshot splash and screen snapshots. Without it `LoomSnapshot` and `LoomSnapshotSplash` render their children, the snapshot methods do nothing and every launch is a normal one.

### `enableReleaseTooling`

`LoomPerformance` and the in-app performance reporter do nothing in a release build until the app opts in. Development builds always have them. In a bare app, set it in `package.json`<!--expo-->; on Expo, set the plugin option of the same name<!--/expo-->. Rebuild the app after changing it.

```json
{"loom": {"enableReleaseTooling": true}}
```

<p class="api-meta"><code>true</code>, <code>false</code> (default)</p>

## Runtime settings

The build switches above are fixed when the app is built. These settings are held in one native table
and read by the renderer, the hosts and JavaScript:

```js
import {Loom} from 'react-native-loom';

Loom.asyncText = false;
Loom.jankBudgetMs = 30;
Loom.jsOnMainThread; // read-only build info
Loom.jsRenderer; // 'loom' | 'fabric', what the bundle contains, read-only
```

Each setting is a native atomic read with a relaxed load, so a read costs what a constant would. A
write applies to work that starts afterwards: the next text draw, the next commit. Nothing is done
per node. Settings that matter mostly at startup (`earlyCreate`, `asyncTextFirstDraw`) should be
written at the top of `index.js`, before the first screen renders. The startup setting `jsFold` and the read-only build info cannot be written from JavaScript at all; set them natively.

### Reading the settings

Each setting below lists its type, default (iOS / Android when they differ), platforms, native config key and debugging override. The native key is the key in the `Loom` dictionary of `Info.plist` and the suffix of `loom.<name>` in the Android manifest.

### Resolution order

At startup the host resolves each setting in this order, each step replacing the last:

1. the built-in default;
2. the app's native config: iOS `Info.plist`, a `Loom` dictionary keyed by setting name; Android,
   `<meta-data android:name="loom.<name>" android:value="...">` in `AndroidManifest.xml`;
3. the debugging overrides: iOS `NSUserDefaults` (including launch arguments) and the
   `LOOM_PROFILE_WORKER` environment variable; Android `debug.loom.*` system properties;
4. JavaScript writes, at any time after.

```xml
<application ...>
  <meta-data android:name="loom.asyncText" android:value="false" />
  <meta-data android:name="loom.jankBudgetMs" android:value="30" />
</application>
```

```xml
<!-- Info.plist -->
<key>Loom</key>
<dict>
  <key>asyncText</key><false/>
  <key>jankBudgetMs</key><integer>30</integer>
</dict>
```

Rules for the JS object:

- An unknown name throws. Assigning to a read-only value throws a `TypeError`.
- Assigning a setting the current platform does not use does nothing; reading it returns its
  default.
- A boolean setting takes a boolean and a number setting takes a number; anything else throws a
  `TypeError`.
- A [compile-time option](/reference/configuration#compile-time-options) that is not built in reads `false`, and a write is
  refused as read-only.
- Under stock React Native (`loom.renderer=false`) `Loom` still imports. `renderer` is `'fabric'`,
  the other settings report their defaults, and writes do nothing (with a development warning).

### `asyncText`

Draw paragraph text on a background queue when it changes inside a box of the same size; see
[Asynchronous text on iOS](/docs/rendering/async-text). With it off, drawings run in `drawRect:` and the
text counters report `syncDisabled`. Read on every draw, so a change applies to the next one. Android's
background text recording (Android 10 and later) has its own switch, read at launch:
`adb shell setprop debug.loom.async_text 0` turns it off.

<p class="api-meta">boolean · default <code>true</code> · iOS · config key <code>asyncText</code> · override <code>NSUserDefaults</code> <code>LoomAsyncText</code>, launch argument <code>-LoomAsyncText NO</code></p>

### `asyncTextFirstDraw`

Draw a paragraph's first appearance in the background too, so its text appears a frame after the
view. Applies to views that draw for the first time after the write; set it at the top of
`index.js` to cover the first screen.

<p class="api-meta">boolean · default <code>true</code> (build default <code>LOOM_IOS_ASYNC_TEXT_FIRST_DRAW</code>) · iOS · config key <code>asyncTextFirstDraw</code> · override <code>NSUserDefaults</code> <code>LoomAsyncTextFirstDraw</code></p>

### `asyncTextResize`

Redraw a one-off resize (a commit, not an animation) in the background. Applies to the next resize.

<p class="api-meta">boolean · default <code>true</code> · iOS · config key <code>asyncTextResize</code> · override <code>NSUserDefaults</code> <code>LoomAsyncTextResize</code></p>

### `earlyCreate`

A commit that creates many views (a first screen, a navigation) sends their creates to the UI
thread as soon as it knows them, so views are built while the worker lays them out. Read per
commit; it only matters for large commits, so set it at the top of `index.js` to cover the first
screen.

<p class="api-meta">boolean · default <code>true</code> · iOS, Android, desktop hosts (<code>kLoomPlatformDesktop</code>) · config key <code>earlyCreate</code> (Android: <code>loom.earlyCreate</code>) · override <code>NSUserDefaults</code> <code>LoomEarlyCreate</code>; <code>debug.loom.earlycreate</code></p>

### `deferHiddenViews`

An extra beyond Fabric. By default Loom mounts hidden views as Fabric does: on iOS a `display: none`
subtree has no views (it is unmounted when it becomes hidden and gets new views when shown), and on
Android its views are mounted and kept, hidden (with `useTraitHiddenOnAndroid`, as on iOS). With
this on, a view that is `display: none` or hidden offscreen when it first mounts is not created
until it is shown, and a view hidden after it was created stays, hidden. Native view state such as
a text input's text survives a hide only in that case.

<p class="api-meta">boolean · default <code>false</code> · iOS, Android, desktop hosts · config key <code>deferHiddenViews</code> (Android: <code>loom.deferHiddenViews</code>) · override <code>NSUserDefaults</code> <code>LoomDeferHiddenViews</code>; <code>debug.loom.deferhidden</code></p>

### `computeAhead`

The worker computes the next commit without waiting for the UI thread to apply the previous result,
and, with JavaScript on its own thread, `measure` waits only for layout to be computed, not for views
to be mounted. `measure` stays synchronous.

<p class="api-meta">boolean · default <code>true</code> · iOS, Android, desktop hosts · config key <code>computeAhead</code> (Android: <code>loom.computeAhead</code>) · override <code>NSUserDefaults</code> <code>LoomComputeAhead</code>; <code>debug.loom.computeahead</code></p>

### `presentFirst`

After the UI thread has applied results, hand the frame to the render server right away (at most once
per 16 ms) instead of when the run loop turn ends, so work queued behind the apply, such as another
library's setup, does not hold up what was just mounted.

<p class="api-meta">boolean · default <code>true</code> · iOS (only where the host provides <code>presentNow</code>) · config key <code>presentFirst</code> · override <code>NSUserDefaults</code> <code>LoomPresentFirst</code>; <code>debug.loom.presentfirst</code></p>

### `jankReporter`

Report main-thread tasks over the budget; see [Finding main-thread jank](/docs/tools/jank-reporter). Read
on every task, so it can be switched while running.

<p class="api-meta">boolean · default <code>true</code> · iOS and Android, debug builds · config key <code>jankReporter</code> (Android: <code>loom.jankReporter</code>) · override <code>NSUserDefaults</code> <code>LoomJankReporter</code>; <code>debug.loom.jank</code> (<code>0</code> turns it off)</p>

### `jankBudgetMs`

Milliseconds a main-thread task may take before the jank reporter reports it. On Android the Java
half of the reporter is updated with each write.

<p class="api-meta">number · default <code>50</code>; minimum <code>1</code> · iOS and Android, debug builds · config key <code>jankBudgetMs</code> (Android: <code>loom.jankBudgetMs</code>) · override <code>NSUserDefaults</code> <code>LoomJankBudgetMs</code>; <code>debug.loom.jank_budget_ms</code></p>

### `profileWorker`

Print worker and commit timing. Most of the timing code is compiled in only with
`loom.profile=true` on Android; the setting then switches its output.

<p class="api-meta">boolean · default <code>false</code> (Android: <code>true</code> when built with <code>loom.profile=true</code>) · iOS, Android · config key <code>profileWorker</code> (Android: <code>loom.profileWorker</code>) · override iOS environment <code>LOOM_PROFILE_WORKER=1</code>, <code>NSUserDefaults</code> <code>LoomProfileWorker</code>; Android build flag <code>loom.profile</code></p>

### `propCheck`

Report style values native would drop or misread (`color: 'reed'`, `width: '10pt'`) as a warning,
with the component and the JSX line that passed them. Set `Loom.propCheck = true` at runtime.

<p class="api-meta">boolean · default <code>false</code> · iOS, Android (development builds) · config key <code>propCheck</code> (Android: <code>loom.propCheck</code>) · override <code>NSUserDefaults</code> <code>LoomPropCheck</code>; <code>debug.loom.prop_check</code></p>

### `transitions`

`false` makes every `transition` style apply at once: for tests and screenshots, or an app's own
reduce-animations switch. The system's reduce motion setting does the same while it is on.
Set `Loom.transitions = false` at runtime.

<p class="api-meta">boolean · default <code>true</code> · iOS, Android · config key <code>transitions</code> (Android: <code>loom.transitions</code>) · override <code>NSUserDefaults</code> <code>LoomTransitions</code>; <code>debug.loom.transitions</code></p>

### `textGlyphBounds`

Android 15+. Text that is as wide as its content measures the wider of its advances and its glyph bounds, so a
glyph that overhangs the last advance (some cursive fonts) is not clipped. Off, the text is as wide as its
advances, as in React Native. Set `Loom.textGlyphBounds = true` at runtime.

<p class="api-meta">boolean · default <code>false</code> · Android · config key <code>textGlyphBounds</code> (Android: <code>loom.textGlyphBounds</code>) · <code>debug.loom.text_glyph_bounds</code></p>

## Startup settings

Read at startup; `jsFold`, the snapshot settings and `initialHermesHeapSize` are fixed once the app runs.

### `jsFold`

With Loom's JS renderer, run the `View` and `Text` trees that `react-native-loom/babel` compiled into
blocks as one fiber each. On by default; set it to false and the compiled code builds the plain elements. Ignored
under the Fabric JS renderer. Read-only for JavaScript (`Loom.jsFold`). See
[Loom's JS renderer](/docs/rendering/js-renderer).

<p class="api-meta">startup setting, <code>true</code> by default<!--expo--> (the Expo plugin option <code>jsFold</code> writes it)<!--/expo--> · iOS, Android · config key <code>jsFold</code> (Android: <code>loom.jsFold</code>) · override <code>NSUserDefaults</code> <code>LoomJsFold</code>; <code>debug.loom.js_fold</code></p>

### `snapshot`

First-screen snapshots: capture the native tree once a screen is ready and replay it before
JavaScript runs on the next launch of the same route. With it off nothing in the snapshot path runs
and a launch is unchanged. Needs the Loom JS renderer, which is the default: under ReactFabric, `capture` records nothing. See [First-screen snapshots](/docs/startup/), [Setup](/docs/startup/setup) and the
[tuning properties](/reference/configuration#snapshot-tuning).

<p class="api-meta">boolean · default <code>false</code> · iOS, Android · config key <code>snapshot</code> (Android: <code>loom.snapshot</code>) · override <code>NSUserDefaults</code> <code>LoomSnapshot</code>; <code>debug.loom.snapshot</code></p>

### `snapshotTrace`

Log one trace line per capture, replay and hydration step through the platform logger. It only
narrows what `snapshot` already enables. See [Debugging](/docs/startup/debugging).

<p class="api-meta">boolean · default <code>false</code> · iOS, Android · config key <code>snapshotTrace</code> (Android: <code>loom.snapshotTrace</code>) · override <code>NSUserDefaults</code> <code>LoomSnapshotTrace</code>; <code>debug.loom.snapshot_trace</code></p>

### `snapshotIgnoreSystemScheme`

Snapshots ignore the system light/dark scheme, so one file serves both. Use it when the app draws
its own theme. It is a startup setting.

<p class="api-meta">boolean · default <code>false</code> · iOS, Android · config key <code>snapshotIgnoreSystemScheme</code> (Android: <code>loom.snapshotIgnoreSystemScheme</code><!--expo-->; Expo plugin option <code>snapshotIgnoreSystemScheme</code><!--/expo-->) · override <code>NSUserDefaults</code> <code>LoomSnapshotIgnoreSystemScheme</code>; <code>debug.loom.snapshot_ignore_system_scheme</code></p>

### `initialHermesHeapSize`

Hermes' initial heap, in megabytes. Hermes starts its first old-generation collection when the heap reaches this size, so a larger value means fewer collections while the app starts, and more memory held before the first one. Loom also has Hermes allocate straight into the old generation until the first commit, or until that first collection if it comes sooner. An app whose startup allocates more than the default sets it from what a profile of its own launch shows (garbage-collection time on the JavaScript thread). It applies only to Hermes, is read before the runtime is built, and is not on the `Loom` object.

<p class="api-meta">number (MB) · default Hermes' own (32) · iOS, Android · config key <code>initialHermesHeapSize</code> (Android: <code>loom.initialHermesHeapSize</code><!--expo-->; Expo plugin option <code>initialHermesHeapSize</code><!--/expo-->) · override <code>NSUserDefaults</code> <code>LoomInitialHermesHeapSize</code>; <code>debug.loom.initial_hermes_heap_size</code></p>

## Build info

### `renderer`

The native renderer in this build.

<p class="api-meta"><code>'loom' | 'fabric'</code> · read-only</p>

### `jsRenderer`

Which JavaScript renderer the bundle contains: Loom's (default) or React Native's `ReactFabric`. Metro decides when it bundles, so changing it means a new bundle; `Loom.jsRenderer` reads the result and is read-only. It is independent of `loom.renderer`, which replaces the native renderer. See [Loom's JS renderer](/docs/rendering/js-renderer).

```js
// metro.config.js
module.exports = withLoom(config, __dirname, {jsRenderer: 'fabric'});
```

For one bundle, set `LOOM_JS_RENDERER=fabric`.<!--expo--> On Expo, set the `jsRenderer` plugin option.<!--/expo-->

<p class="api-meta"><code>'loom' | 'fabric'</code> · default <code>'loom'</code> · Metro option <code>jsRenderer</code> · read-only in JavaScript</p>

### `jsOnMainThread`

JavaScript runs on the thread that owns native views (`loom.js` is `main`). See [Choosing a mode](/docs/start/modes).

<p class="api-meta"><code>boolean</code> · read-only</p>

### `worker`

Layout runs on a worker thread.

<p class="api-meta"><code>boolean</code> · read-only</p>

### `version`

The `react-native-loom` package version.

<p class="api-meta"><code>string</code> · read-only</p>
