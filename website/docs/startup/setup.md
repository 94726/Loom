---
aside: false
---

# Setup

::: warning Experimental
First-screen snapshots are experimental and under development. Their behavior, APIs and stored format can change between releases. Use them with care: a snapshot is a copy of what was on screen, saved on the device. Keep private data out of it by marking such screens `sensitive`, wrapping private parts in [LoomShell](/docs/startup/loomshell), and calling `clearAll()` on logout ([Privacy](/docs/startup/privacy)).
:::

This page turns snapshots on, saves a first screen and names the launch. Read it when you add
snapshots to an app.

## Install

Add the package next to `react-native-loom`:

```sh
npm install @react-native-loom/startup
```

The package is JavaScript only, so nothing is linked. You still import the JavaScript API from `react-native-loom`.

## Turn them on

Snapshots need the [Loom JS renderer](/docs/rendering/setup), the default: it records
the screen for `capture`, and it is what lets React adopt the replayed views. Under ReactFabric,
`capture` does nothing. Then set `snapshot`:

<!--expo-->- **Expo:** `["react-native-loom", {"snapshot": true}]` in the config plugins<!--/expo-->
- **Android:** `<meta-data android:name="loom.snapshot" android:value="true"/>` in the manifest, or `adb shell setprop debug.loom.snapshot 1` while debugging
- **iOS:** `snapshot` in the `Loom` dictionary of `Info.plist`, or the `-LoomSnapshot YES` launch argument while debugging

The setting is read at startup. `snapshotTrace` is switched on the same way
(`debug.loom.snapshot_trace`, `LoomSnapshotTrace`); see [Debugging](/docs/startup/debugging).

## Capture the screen

Save the screen once it shows its content, on every launch:

```js
import {LoomSnapshot} from 'react-native-loom';

<LoomSnapshot route="home">
  <HomeScreen />
</LoomSnapshot>
```

`route` names the screen (the route key). The component captures the screen once, `delay` ms after
it mounts (default 500), and renders only its children. Every `LoomShell` inside it shows as
placeholders on the replayed launch. For full control, call `LoomSnapshot.capture('home')` yourself,
for example in an effect that runs when the first screen has its data.

Render it (or call `capture`) unconditionally. On a launch that was replayed, it does nothing. On any other launch it saves the screen, which refreshes a snapshot that
expired, was dropped, or belongs to another environment.

### `maxAgeMs`

A prop of `LoomSnapshot` and an option of `capture`. How long the snapshot stays valid. Default 24 hours (`0` also means 24 hours). An older one is a miss and is deleted.

### `sensitive`

A prop of `LoomSnapshot` and an option of `capture`. Set to `true` to not save this screen.

## When recording stops

Recording starts with the first render and stops on its own after 20,000 nodes or 20 seconds, so an
app that never calls `capture` does not keep recording.

## How many files

The store keeps at most 16 files, and a route keeps at most 4 environments. An environment is the
combination of app version, build number, OS version (`Platform.Version`: the iOS system version,
the Android API level), color scheme, variant, locale, font scale and window size (rounded to 1 dp). The least recently used file goes first.

An app that draws its own theme can share one snapshot between light and dark with the
`snapshotIgnoreSystemScheme` setting (<!--expo-->Expo option `snapshotIgnoreSystemScheme`, <!--/expo-->`debug.loom.snapshot_ignore_system_scheme` on Android, the `Loom` dictionary on iOS).

## Name the launch

A snapshot is looked up by the launch key, which says which screen this launch opens.

- **Android:** `LoomSnapshotEvents.setLaunchKey(key)` called before the first surface starts, then the launching Intent's data URI, then `default`
- **iOS:** `+[RCTSurfacePresenter loomSetSnapshotLaunchKey:]` before the first surface starts, then the `LoomSnapshotLaunchKey` user default (launch argument `-LoomSnapshotLaunchKey <key>`), then the launching deep link, then `default`

An app with one launch screen needs none of this: every launch uses `default`. An app that opens
different screens from deep links gets one snapshot per link automatically.

On iOS, a scene-based app passes its URL with `+[RCTSurfacePresenter loomSetSnapshotLaunchURL:]`
from `scene:willConnectToSession:options:`.

The route key you pass to `capture` is the name the snapshot is stored under; the launch key picks
which stored route a launch replays.

## Check it works

1. Launch once. Loom records the screen and `capture` saves it.
2. Launch again. Loom records it a second time and compares it with the first.
3. Launch a third time. The saved screen appears before JavaScript loads.

A screen that renders differently on the first two launches never replays; see [Misses](/docs/startup/misses).

## Next

- [LoomShell](/docs/startup/loomshell) for screens made of data.
- [Bundled snapshots](/docs/startup/bundled) for the first launch after an install.
