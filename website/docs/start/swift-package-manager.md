# Swift Package Manager

React Native 0.89 and newer can build an app's iOS side with Swift Package Manager (SPM) instead of CocoaPods. React Native then links prebuilt frameworks and builds no source of its own. Loom works the same way: `loom spm` swaps Loom's React core into the frameworks the app links, and keeps React Native's Hermes and dependencies.

## Set up

Move the app to SPM with React Native's own command, then install Loom:

```sh
npx react-native spm add --deintegrate
npm install react-native-loom
npx loom setup
```

`setup` detects the SPM project. It skips the Podfile, edits the same other files as for CocoaPods, and runs `loom spm`. Build the app in Xcode or with `npx react-native run-ios`.

An app that is already on Loom with CocoaPods moves over the same way: run `npx react-native spm add --deintegrate`, then `npx loom spm`.

## `loom spm`

Builds the app's Debug and Release artifact folders under `node_modules/.loom` and runs `react-native spm update` against them. Run it again after changing the React Native or Loom version, `loom.js` or `loom.releaseProfiling`. `npx loom doctor` reports a core that does not match.

### `loom.js`

Where JavaScript runs, `main` or `background` (the default), as in [Choosing a mode](/docs/start/modes). Set it in `ios/Podfile.properties.json` or as `LOOM_JS`. With SPM it reaches the runtime through a small generated module, `LoomRuntimeConfig`, that `loom spm` declares under `swiftpmConfig.modules` in `package.json`. Rerun `loom spm` after changing it.

### `loom.releaseProfiling`

Links the Release core that keeps DevTools and tracing, in the Release configuration.

### `--from`

A folder with locally built core tarballs, instead of downloading Loom's published ones. It takes the published names or the `ReactCoreDebug.xcframework.tar.gz` and `ReactCoreRelease.xcframework.tar.gz` that the prebuild writes.

### `LOOM_SPM_FROM`

The same as `--from`, as an environment variable, so `loom setup` can use local cores too.

### `loom.renderer`

`false` links React Native's own core and leaves out Loom's library changes. Switch the JS side with `npx loom setup --js-renderer fabric`.

### `LOOM_MAVEN_REPOSITORY`

A Maven repository to download Loom's core from instead of Maven Central, for a mirror.

## Libraries

A library with a `Package.swift` of its own builds as it does without Loom. For one that has only a podspec, run `npx react-native spm scaffold`, as for any SPM app. Libraries compile against the headers in Loom's core, which keep React Native's public C++ and Objective-C surface.

### Reanimated

For a supported Reanimated, `loom setup` adds a `dependencies` entry to `react-native.config.js`. Autolinking then links a mirrored copy of Reanimated's package, built from `node_modules` with Loom's layout-animations adapter and the feature flags Loom needs, so `node_modules` stays untouched. The rest of the setup is the same as for CocoaPods, including [Worklets Bundle Mode](/docs/motion/reanimated#worklets-bundle-mode-is-required).

## Expo

Set `"useCocoaPods": false` under `ios` in the app config, add `react-native-loom` to `plugins`, then run:

```sh
npx expo prebuild --clean
npx loom spm
```

`loom spm` runs React Native's own SwiftPM script, so it needs no community CLI. Run it again after each `expo prebuild`.

## Not available with SPM

`loom.compileFromSource` builds the core from source through CocoaPods. With SPM the core is always the prebuilt one.

### Re.Pack

Re.Pack's iOS module mixes Swift and Objective-C++ in one target, which React Native's Swift Package Manager support cannot compile, so an app that uses Re.Pack stays on CocoaPods. Bundling with Rspack works the same in either.
