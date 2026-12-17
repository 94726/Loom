# Manual setup

`npx loom setup` makes these edits. Make them by hand when it skips a step, or to see what it does. Each one is independent, so a custom setup can apply only the ones it needs.<!--expo--> For Expo, the config plugin makes them ([Getting started](/docs/start/getting-started)).<!--/expo-->

## Android settings script

Apply Loom's settings script in `android/settings.gradle`:

```groovy
apply from: file("../node_modules/react-native-loom/integration/android/loom.settings.gradle")
```

## Android Gradle plugin

Point the React Native Gradle plugin at Loom's tree in `android/app/build.gradle`:

```groovy
react {
  reactNativeDir = file("../../node_modules/.loom/react-native")
}
```

Release builds with R8 (`minifyEnabled`) and `shrinkResources` need no extra keep rules: the settings script and
Loom's classes keep what Loom's native code and startup settings read.

## iOS Podfile

An app built with Swift Package Manager has no Podfile: see [Swift Package Manager](/docs/start/swift-package-manager).

In `ios/Podfile`, load Loom and use its React Native path:

```ruby
require_relative '../node_modules/react-native-loom/integration/ios/loom_pods'
require File.join(Loom.react_native_path(__dir__), 'scripts/react_native_pods')

use_react_native!(
  :path => Loom.react_native_path(__dir__),
  # ...your existing options...
)
```

These two lines replace whatever loaded `react_native_pods` before (`require`, `require_relative`, or a helper such as `node_require`). Pass the same path to `react_native_post_install`, which otherwise uses React Native's own tree:

```ruby
react_native_post_install(installer, Loom.react_native_path(__dir__), :mac_catalyst_enabled => false)
```

then run `bundle exec pod install` in `ios/`.

## Metro config

Wrap the Metro config in `withLoom`:

```js
// metro.config.js
const {getDefaultConfig, mergeConfig} = require('@react-native/metro-config');
const {withLoom} = require('react-native-loom/integration/metro');

module.exports = withLoom(mergeConfig(getDefaultConfig(__dirname), {}), __dirname);
```

With another Metro wrapper (a UI kit's, Reanimated's), apply `withLoom` last.

## React Native CLI path

Point the CLI at the same tree:

```js
// react-native.config.js
module.exports = {reactNativePath: require('react-native-loom/integration/reactNativePath')(__dirname)};
```

The helper materializes the tree when a package manager pruned it (`pnpm install`, a branch switch), so React Native CLI commands keep working without a `postinstall` script.

## JS renderer

The Loom JS renderer needs no setting: `withLoom` bundles it.

## Babel plugin

The Babel plugin, which makes Loom state work and folds view trees
([The compiler](/docs/state/compiler)):

```js
// babel.config.js
module.exports = {
  presets: ['module:@react-native/babel-preset'],
  plugins: ['react-native-loom/babel'],
};
```

## TypeScript

`tsconfig.json` extends the config `loom materialize` writes, which resolves `react-native`'s types from Loom's tree
and adds Loom's props and style types:

```json
{"extends": ["@react-native/typescript-config", "./node_modules/.loom/tsconfig.json"]}
```

Keep your current base first. When your config's `extends` chain sets `types`, list `react-native-loom/props` there
too, because a `types` list replaces the one it extends:

```json
{"compilerOptions": {"types": ["jest", "react-native-loom/props"]}}
```

## iOS with dynamic frameworks

Loom works with `use_frameworks! :linkage => :dynamic`, where React Native builds from source and every pod is its own framework. A library that uses a React Native framework links it by declaring the dependency; for one that does not, add the framework to that pod in `post_install`:

```ruby
post_install do |installer|
  installer.pods_project.targets.each do |t|
    next unless t.name == '<the pod>'
    t.build_configurations.each do |c|
      c.build_settings['OTHER_LDFLAGS'] = ['$(inherited)', '-framework "React_FabricImage"', '-framework "CoreModules"']
    end
  end
  react_native_post_install(installer, Loom.react_native_path(__dir__))
end
```

`loom setup` points `react_native_post_install` at Loom's tree whatever path expression the Podfile used. Static linkage, the default, needs nothing extra.

