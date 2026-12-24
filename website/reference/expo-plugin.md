# Expo plugin

The `react-native-loom` config plugin applies Loom's Android, iOS and Metro edits on every
`npx expo prebuild` and writes the startup settings. Read this page for the meaning and default of
each option.

```json
{
  "expo": {
    "plugins": [
      [
        "react-native-loom",
        {
          "jsRenderer": "loom",
          "snapshot": true,
          "snapshots": {"bundledDir": "loom-snapshots"}
        }
      ]
    ]
  }
}
```

Every option is optional. A wrong type fails the prebuild with a message naming the option. Run
`prebuild` again after changing one.

## Build switches

### `renderer`

Loom's renderer, or plain React Native. See [Settings](/reference/settings#build-switches).

With the renderer on, the plugin turns off Expo's own precompiled React Native on iOS (`ios.buildReactNativeFromSource` and `EXPO_USE_PRECOMPILED_MODULES`), because it is React Native's stock core: the build then takes Loom's prebuilt core, or compiles Loom from source with [`compileFromSource`](#compilefromsource). Static frameworks (`useFrameworks: "static"` in `expo-build-properties`) build too.

<p class="api-meta"><code>boolean</code> · default <code>true</code></p>

### Source builds of React Native

`expo-build-properties` with `android.buildReactNativeFromSource` adds a second include of `react-native` to `android/settings.gradle`. The plugin removes it after the prebuild, because Loom includes the materialized tree instead, so an app that already builds from source needs no change.

### `js`

Where JavaScript runs. See [Choosing a mode](/docs/start/modes).

<p class="api-meta"><code>&#x27;main&#x27; | &#x27;background&#x27;</code> · default <code>&#x27;background&#x27;</code></p>

### `releaseProfiling`

Release builds that keep DevTools and tracing.

<p class="api-meta"><code>boolean</code> · default <code>false</code></p>

### `compileFromSource`

Build Loom from source instead of taking its prebuilt core, on both platforms. Left out, the build takes the prebuilt
when one is published for the installed Loom version and builds from source otherwise. See
[`loom.compileFromSource`](/reference/settings#loom-compilefromsource).

<p class="api-meta"><code>boolean</code> · default unset</p>

## Startup settings

Written to the manifest (`loom.<name>`) and the `Loom` dictionary of `Info.plist`.

### `jsRenderer`

[The Loom JS renderer](/docs/rendering/js-renderer), on by default. `'fabric'` bundles React Native's own JS renderer
instead; the plugin writes the choice into `metro.config.js`.

<p class="api-meta"><code>'fabric' | 'loom'</code> · default <code>'loom'</code></p>

### `jsFold`

[Folding](/docs/rendering/folding). Has an effect only with the Loom JS renderer, the default.

<p class="api-meta"><code>boolean</code> · default <code>true</code></p>

### `snapshot`

[First-screen snapshots](/docs/startup/setup).

<p class="api-meta"><code>boolean</code> · default <code>false</code></p>

### `snapshotTrace`

[Snapshot trace](/docs/startup/debugging).

<p class="api-meta"><code>boolean</code> · default <code>false</code></p>

### `snapshotIgnoreSystemScheme`

One snapshot for light and dark.

<p class="api-meta"><code>boolean</code> · default <code>false</code></p>

### `launchText`

[Save the first screen's text](/reference/settings#launchtext) to lay it out ahead of time in the next launch.

<p class="api-meta"><code>boolean</code> · default <code>true</code></p>

### `initialHermesHeapSize`

[Hermes' initial heap](/reference/settings#initialhermesheapsize) in megabytes. Left out, Hermes' default.

<p class="api-meta"><code>number</code> · default unset</p>

## Bundled snapshots

### `snapshots`

Copies the directory (the output of `loom snapshot pull`) into `android/app/src/main/assets/loom-snapshots` and into the iOS app bundle as the folder reference `loom-snapshots`. The directory must exist. See [Bundled snapshots](/docs/startup/bundled).

<p class="api-meta"><code>&#123;bundledDir: string&#125;</code></p>

## Features

The optional features are packages you install in the app, each from its own guide; see [Feature packages](/reference/settings#feature-packages). The plugin takes one setting.

### `enableReleaseTooling`

Keeps `LoomPerformance` and the in-app performance reporter in release builds. Without it they do nothing in a release build.

<p class="api-meta"><code>boolean</code> · default <code>false</code></p>

## Expo SDK

Each Loom release line works with the Expo SDK that ships its React Native minor:

- The @@rn@@ line works with Expo SDK @@expo@@.

Install the Loom line that matches your SDK's React Native minor ([Getting started](/docs/start/getting-started#loom-and-react-native-versions)).
