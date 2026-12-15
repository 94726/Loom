# Loom React Native app

A new React Native app connected to Loom the way [Getting started](../../website/docs/start/getting-started.md) describes, with Yarn. Its one screen shows the renderer it runs on. The steps below connect your own new app the same way.

## Before you start

- React Native 0.87 or newer, on the New Architecture with Hermes, and the React version that release uses.
- Node.js 20 or newer.
- The Loom release line that matches your React Native minor: Loom 0.89 for React Native 0.89, and so on. The peer dependency enforces it ([versions](../../website/docs/start/getting-started.md#loom-and-react-native-versions)).

## Connect a new app

**1. Create the app** on a React Native minor that has a Loom line, and add that line:

```sh
npx @react-native-community/cli@latest init MyApp --version 0.89.0 --pm yarn
cd MyApp
yarn add react-native-loom@0.89
```

Use the same minor in both commands: `init` takes a full version, `react-native-loom@0.89` the line. Without `--version`, `init` takes the newest React Native, which can be a minor Loom does not support yet; `react-native-loom@latest` would then be the previous line, and the install fails on the version check.

**2. Install CocoaPods** for iOS. A new app has none yet, and `loom setup` runs `pod install` through this one:

```sh
bundle install
```

**3. Run setup:**

```sh
npx loom setup
```

It checks that the versions match, then asks where JavaScript runs: on its own thread (`background`, the default) or on the main thread (`main`). [Choosing a mode](../../website/docs/start/modes.md) explains the difference; `--js background` or `--js main` answers without asking. Then it edits the files listed under [What `loom setup` changed](#what-loom-setup-changed) and runs `pod install`.

With Yarn 2 or newer, setup first sets `nodeLinker: node-modules` in `.yarnrc.yml` and asks you to run `yarn install` and setup again ([Yarn](../../website/docs/start/getting-started.md#yarn)). Yarn 1 needs nothing.

**4. Check it:**

```sh
npx loom doctor
```

**5. Build the native app again, and restart Metro with an empty cache.** Setup changes Gradle, CocoaPods and Metro, so reloading the JavaScript is not enough:

```sh
yarn start --reset-cache
```

```sh
yarn android   # or yarn ios
```

In the app, `Loom.renderer` and `Loom.jsRenderer` from `react-native-loom` read `'loom'`, as this app's screen shows.

Expo apps, Jest, optional features (lists, paint, transitions, startup snapshots) and monorepos have their own sections in [Getting started](../../website/docs/start/getting-started.md).

## How this app was made

The same steps, with three differences for this repository:

```sh
npx @react-native-community/cli@latest init LoomRnApp --directory loom-rn-app --package-name com.loomrnapp --version 0.89.0 --pm yarn
cd loom-rn-app
yarn add react-native-loom@file:../../packages/react-native-loom
npx loom setup --skip-pods
```

- React Native is pinned to the release this checkout's Loom is locked to.
- `react-native-loom` comes from `packages/react-native-loom`, so the app runs the Loom in this checkout instead of the one on npm.
- `--skip-pods` leaves `pod install` to `yarn pods`, which also runs `bundle install`.

`.yarnrc.yml` sets `nodeLinker: node-modules`, which Yarn 2 and newer need and Yarn 1 ignores.

## What `loom setup` changed

Everything else is the React Native template. Setup marks some of its lines with a `react-native-loom` comment; the list below is the full set.

### Android

- **`android/settings.gradle`**: applies Loom's settings script, which builds `node_modules/.loom/react-native` (React Native with Loom's overrides) and builds the app against it.
- **`android/app/build.gradle`**: points `reactNativeDir` at that tree, so codegen reads it.
- **`android/gradle.properties`**: the build switches, `loom.renderer=true` and `loom.js=background`.
- **`AndroidManifest.xml`**: `loom.jsRenderer` metadata, which turns on Loom's JS renderer.

### iOS

- **`ios/Podfile`**: loads Loom's pod helpers and takes React Native from Loom's tree instead of `node_modules/react-native`.
- **`ios/Podfile.properties.json`** (new): the same two build switches as Android.
- **`Info.plist`**: a `Loom` dictionary with `jsRenderer`, as on Android.

### JavaScript and TypeScript

- **`metro.config.js`**: wraps the config in `withLoom`, so Metro bundles `react-native` from Loom's tree.
- **`react-native.config.js`** (new): points the React Native CLI (autolinking, `run-android`, `run-ios`) at the same tree.
- **`babel.config.js`**: adds `react-native-loom/babel`, the compiler for Loom state and view folding.
- **`tsconfig.json`**: extends Loom's generated types and adds `react-native-loom/props`.

`node_modules/.loom/` is generated: never edit it. `npx loom doctor` (`yarn doctor`) checks that every step is applied.

## Run

```sh
yarn install
yarn android
```

For iOS:

```sh
yarn pods
yarn ios
```

The screen reads `Running on Loom`, with `loom` as the renderer and the JS renderer.

After changing `packages/react-native-loom`, run `yarn install --force` to copy it again, then restart Metro with `yarn start --reset-cache`.
