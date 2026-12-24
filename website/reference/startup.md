---
outline: [2, 3]
---

# Startup

::: warning Experimental
First-screen snapshots are experimental and under development. Their behavior, APIs and stored format can change between releases. A snapshot is a copy of what was on screen, saved on the device: mark private screens `sensitive` and call `clearAll()` on logout ([Privacy](/docs/startup/privacy)).
:::

Components and calls that show content before JavaScript has finished. Snapshots are a startup setting,
off by default; see [Snapshots](/docs/startup/) and [Setup](/docs/startup/setup).

## Screens that open at once

Guide: [Screens that open at once](/docs/startup/screens). Both need the Loom JS renderer.

### `LoomScreenSnapshot`

A screen that opens at once from a picture of its last visit (native views laid out again), while its
children render in a transition.

<p class="api-meta"><code>ComponentType&lt;LoomScreenSnapshotProps&gt;</code> · takes View props</p>

```tsx
<LoomScreenSnapshot id="profile" style={{flex: 1}}>
  <Profile />
</LoomScreenSnapshot>
```

#### `id`

Names the screen; one snapshot per id.

<p class="api-meta"><code>string</code> · required</p>

#### `sensitive`

Never stores the screen.

<p class="api-meta"><code>boolean</code></p>

### `LoomScreenPrerender`

Renders screens the user hasn't opened yet, hidden and one at a time once the app is idle, so each
`LoomScreenSnapshot` is stored before the first visit. Place it inside the providers the screens need.
Screens that already have a snapshot are skipped.

<p class="api-meta"><code>ComponentType&lt;LoomScreenPrerenderProps&gt;</code></p>

#### `screens`

In order. `render` returns the screen's content, without its `LoomScreenSnapshot`.

<p class="api-meta"><code>Array&lt;&#123;id, render&#125;&gt;</code> · required</p>

#### `enabled`

Set it to `false` to pause, for example while the user scrolls or on a slow network.

<p class="api-meta"><code>boolean</code> · default <code>true</code></p>

## First-screen snapshots

Guide: [First-screen snapshots](/docs/startup/).

### `LoomSnapshot`

Captures the screen under `route` once, `delay` ms after it mounts. The next launch of that route replays
it, with every `LoomShell` inside shown as placeholders. It renders only its children, and does nothing
when snapshots are off.

<p class="api-meta"><code>FunctionComponent&lt;LoomSnapshotProps&gt; &amp; LoomSnapshotApi</code></p>

```tsx
<LoomSnapshot route="home">
  <Home />
</LoomSnapshot>
```

#### `route`

The route the screen is stored and replayed under.

<p class="api-meta"><code>string</code> · required</p>

#### `delay`

Milliseconds after mount before the capture, so the screen has settled.

<p class="api-meta"><code>number</code> · default <code>500</code></p>

#### `sensitive`

Skips the capture, for a screen showing private data.

<p class="api-meta"><code>boolean</code></p>

#### `maxAgeMs`

The snapshot replays only while younger than this. `0` is the default. A bundled snapshot has no age limit.

<p class="api-meta"><code>number</code> · default <code>24 hours</code></p>

### `LoomSnapshot.capture`

Captures the current screen under `routeKey`. Does nothing when snapshots are off.

<p class="api-meta"><code>capture(routeKey: string, options?: &#123;sensitive?, maxAgeMs?&#125;): void</code></p>

### `LoomSnapshot.disable`

Forgets the route's snapshot now.

<p class="api-meta"><code>disable(routeKey: string): void</code></p>

### `LoomSnapshot.clearAll`

Deletes every stored snapshot and the saved [launch text](/docs/startup/privacy#launch-text). The next launch is a normal one and captures again.

<p class="api-meta"><code>clearAll(): void</code></p>

### `LoomSnapshot.invalidate`

`clearAll`, for a content change the app knows about. The reason shows in the snapshot trace.

<p class="api-meta"><code>invalidate(reason: string): void</code></p>

### `LoomSnapshot.setVariant`

Names the app's variant, such as a theme or a plan. Snapshots are kept per variant: the key is saved and
applies to the next launch's replay. Keep the number of distinct keys small.

<p class="api-meta"><code>setVariant(key: string): void</code></p>

### `LoomSnapshot.status`

What the store holds; `null` when snapshots are unavailable.

<p class="api-meta"><code>status(): LoomSnapshotStatus | null</code></p>

- `launchRoute`: the route this launch replayed, or `null`.
- `lastLaunch`: `{launchKey, outcome, readMs, parseMs}`.
- `variant`: the variant key in effect (`''` when none).
- `bundled`: how many snapshot files the build ships.
- `routes`: one entry per route, `{route, disabled, variants}`. Each variant (at most four, one per
  environment) is `{file, mismatches, disabled, ageMs}` plus, when known, `bytes`, `nodes`,
  `appVersion`, `buildNumber`, `osVersion`, `scheme`, `variant`, `locale`, `width`, `height` and
  `fontScale`.

### `LoomSnapshot.isHydrating`

True while a replayed screen is being hydrated.

<p class="api-meta"><code>isHydrating(): boolean</code></p>

### `LoomSnapshot.isReplayed`

True when this launch's first screen was replayed from a snapshot. Constant after the first render.

<p class="api-meta"><code>isReplayed(): boolean</code></p>

### `LoomShell`

A region a snapshot stores as placeholders. Where nothing is replayed it is a plain `View`. Guide:
[LoomShell](/docs/startup/loomshell).

<p class="api-meta"><code>ComponentType&lt;LoomShellProps&gt;</code> · takes View props</p>

#### `id`

Names the region in the snapshot.

<p class="api-meta"><code>string</code> · default <code>'shell'</code></p>

#### `ready`

While `false`, the children aren't mounted and the placeholders stay up.

<p class="api-meta"><code>boolean</code> · default <code>true</code></p>

#### `color`

The placeholder color. The default is a neutral gray that follows the color scheme.

<p class="api-meta"><code>string</code></p>

## Splash

Guide: [Splash screens](/docs/startup/splash).

### `LoomSnapshotSplash`

The app's splash. A normal launch renders the children over the app, and native draws the splash once.
A replayed launch renders nothing: native shows the drawn splash over the replayed screen on its first
frame and plays `animation`, before any JavaScript runs. Without the Loom renderer it renders the
children.

<p class="api-meta"><code>FunctionComponent&lt;LoomSnapshotSplashProps&gt;</code></p>

```tsx
<LoomSnapshotSplash animation={LoomSnapshotSplash.presets.zoom()} play onFinish={hide}>
  <LoomSnapshotSplash.Target id="logo">
    <Logo />
  </LoomSnapshotSplash.Target>
</LoomSnapshotSplash>
```

#### `animation`

What a replayed launch plays, by target. `root` is the splash itself; any other key is the `id` of a `Target` (its `nativeID`). Each target is drawn without the targets inside it, so nested parts animate on their own. `{duration, targets}` sets a default duration (500 ms) for targets that give none.

<p class="api-meta">required</p>

#### `play`

Plays `animation` on a normal launch too, with the native driver and the same values a replay plays, then unmounts. Without it the app animates the children itself.

<p class="api-meta"><code>boolean</code></p>

#### `hold`

With `play`, milliseconds a normal launch shows the splash before playing. A replay never holds.

<p class="api-meta"><code>number</code></p>

#### `captureDelay`

Milliseconds after mount before native draws the splash.

<p class="api-meta"><code>number</code> · default <code>300</code></p>

#### `onFinish`

The splash is gone, after `play` finishes or at mount on a replayed launch.

<p class="api-meta"><code>() =&gt; void</code></p>

#### `onLayout`, `style` and `children`

As on `View`.

### `LoomSnapshotSplash.Target`

A part of the splash that `animation` moves by `id`, which is also its `nativeID`.

<p class="api-meta"><code>FunctionComponent&lt;&#123;id, style?, pointerEvents?, children&#125;&gt;</code></p>

### `LoomSnapshotSplash.presets`

Ready-made animations; each takes `{logo?: string, duration?: number}`, and `logo` defaults to `'logo'`.

<p class="api-meta"><code>fade</code>, <code>zoom</code>, <code>reveal</code>, <code>slideUp</code></p>

- `fade()`: the splash fades out. 250 ms.
- `zoom()`: the logo dips, then zooms past the screen while the background fades. 450 ms.
- `reveal()`: the logo shrinks and fades while the background grows and fades. 450 ms.
- `slideUp()`: the logo pops, then the splash slides up and away. 500 ms.

### `LoomSplashTarget`

A target's animation: keyframes by percentage (`0` to `100`, or `from` and `to`),
`{keyframes, duration?, delay?}`, or a Reanimated `Keyframe`. A keyframe sets `opacity`, `scale`,
`translateX`, `translateY` and `rotate`, flat or in `transform` form, and an optional `easing` for the
segment that ends at it (any `(t) => number`, React Native's or Reanimated's `Easing`).

## Native snapshot API

For launch code that runs before JavaScript. See [Setup](/docs/startup/setup) and [Privacy](/docs/startup/privacy).

### `Android`

<p class="api-meta"><code>LoomSnapshotEvents</code></p>

- `setLaunchKey(key)`: the route this launch replays.
- `setVariant(key)`: the app's variant, as `LoomSnapshot.setVariant`.
- `clearAll(context)`: deletes every stored snapshot and the saved launch text.
- `addFirstFrameListener(listener)`: called when the replayed screen's first frame is drawn.

### `iOS`

<p class="api-meta"><code>RCTSurfacePresenter</code> class methods</p>

- `loomSetSnapshotLaunchKey:`: the route this launch replays.
- `loomSetSnapshotLaunchURL:`: the route, from the launch URL.
- `loomSetSnapshotVariant:`: the app's variant.
- `loomClearSnapshots`: deletes every stored snapshot and the saved launch text.
- The `LoomSnapshotFirstFrame` notification posts when the replayed screen's first frame is drawn.

## Types

- **`LoomScreenSnapshotProps`**, **`LoomScreenPrerenderProps`**, **`LoomShellProps`**,
  **`LoomSnapshotProps`**, **`LoomSnapshotSplashProps`**, **`LoomSnapshotSplashTargetProps`**: the props
  above.
- **`LoomSnapshotCaptureOptions`**: `{sensitive?, maxAgeMs?}`.
- **`LoomSnapshotApi`**, **`LoomSnapshotStatus`**: the `LoomSnapshot` methods and what `status()` returns.
- **`LoomSplashTarget`**, **`LoomSplashKeyframes`**, **`LoomSplashKeyframe`**: a target's animation, its
  keyframes by percentage, and one keyframe.
- **`LoomSplashPreset`**, **`LoomSplashPresetOptions`**: a preset function and its `{logo?, duration?}`.
