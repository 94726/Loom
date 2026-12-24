---
aside: false
---

# Privacy and the lifecycle API

::: warning Experimental
First-screen snapshots are experimental and under development. Their behavior, APIs and stored format can change between releases. Use them with care: a snapshot is a copy of what was on screen, saved on the device. Keep private data out of it by marking such screens `sensitive`, wrapping private parts in [LoomShell](/docs/startup/loomshell), and calling `clearAll()` on logout.
:::

A snapshot is a copy of a screen in the app's private storage (`filesDir` on Android, Caches on
iOS). Read this page to handle logout, sensitive screens and screens that differ per user or theme.

```js
import {LoomSnapshot} from '@react-native-loom/startup';

LoomSnapshot.capture('inbox', {sensitive: true}); // never saved
LoomSnapshot.disable('inbox'); // forget this route now
LoomSnapshot.clearAll(); // logout: delete every snapshot and the saved launch text
LoomSnapshot.invalidate('catalog-updated'); // clearAll, with the reason in the trace
LoomSnapshot.setVariant('pro'); // keep separate snapshots per variant
```

## Logout

Call `clearAll()`. Native code can do the same: `LoomSnapshotEvents.clearAll(context)` on Android,
`+[RCTSurfacePresenter loomClearSnapshots]` on iOS. The next launch is normal and captures again.

## Launch text

With snapshots on or off, Loom saves the text laid out in the first second of a launch (`noBackupFilesDir` on
Android, Caches on iOS) and lays it out ahead of time in the next launch. The file holds the text itself.
`sensitive` and LoomShell do not apply to it.

`clearAll()` deletes the file and saves nothing more until the app is started again. To never save it, set
[`launchText`](/reference/settings#launchtext) to false:

::: code-group

```xml [AndroidManifest.xml]
<application>
  <meta-data android:name="loom.launchText" android:value="0" />
</application>
```

```xml [Info.plist]
<key>Loom</key>
<dict>
  <key>launchText</key>
  <false/>
</dict>
```

:::

## Sensitive screens

`capture(route, {sensitive: true})` saves nothing. For a screen that mixes private and public
content, wrap the private part in [LoomShell](/docs/startup/loomshell): its text, image URIs and
accessibility labels are never written to disk.

Bundled snapshots ship in your binary, so bundle only screens that are the same for everyone, or
LoomShell regions.

## Variants

If the first screen differs by theme, plan or role, name it with `setVariant`. Snapshots are kept
per variant. The key applies from the next launch, and a capture records the variant set when it
runs. Native code can set it before the first surface with `LoomSnapshotEvents.setVariant` or
`+[RCTSurfacePresenter loomSetSnapshotVariant:]`, which wins over the JavaScript call.

Keep the number of keys small: a route keeps at most four environments, and the store keeps at most
16 files.

## Status

`LoomSnapshot.status()` returns what the store holds: routes, their environments, the last launch's
outcome and how many bundled files the build ships. `isReplayed()` and `isHydrating()` tell your
code what the current launch is doing. See the [API reference](/reference/startup#loomsnapshot).
