<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/loom-icon-dark.svg">
  <img src="brand/loom-icon-light.svg" alt="Loom" width="120" height="120">
</picture>

# Loom

**A faster renderer for React Native.**

<a href="website/docs/start/what-is-loom.md">Documentation</a> ·
<a href="website/docs/start/getting-started.md">Getting started</a> ·
<a href="website/docs/compatibility/libraries.md">Supported libraries</a> ·
<a href="website/benchmarks.md">Benchmarks</a>

</div>

<!-- The documentation links point at the docs sources in this repository. They move to the docs site URL once it is deployed. -->

Loom is a drop-in replacement for Fabric, React Native's renderer. Your app and its libraries run as they are, with less work in every commit.

## Same API

Nothing in your code changes. Components, libraries and Reanimated work unchanged, because Loom presents Fabric's C++ contracts on its own node tree. It is not a fork: Loom is a package of hash-tracked overrides applied to the unmodified `react-native` from npm, so taking a React Native release is a version bump plus `loom upgrade`. A build switch turns it off and gives you stock React Native back.

## Faster

Loom does less work in every commit: it updates the nodes React changed in place and emits one batch of view operations, with no clone-and-diff step. JavaScript can run on the main thread, so a tap's result is drawn in the frame a native app would draw it in, or on its own thread, so heavy JavaScript never blocks a frame.

On a low-end Android phone (Infinix X6516), Loom launches 34% faster than stock React Native on average across 20 screens, and uses less CPU per frame when scrolling lists and running animations. The method and every number are in the [benchmarks](website/benchmarks.md).

## Install

```sh
npm install react-native-loom@<your React Native minor>
```

Loom tracks React Native releases and supports React Native 0.87 and newer. Each React Native minor has its own Loom line with the same number, so install the one that matches your app; the newest Loom can be a line behind the newest React Native ([versions](website/docs/start/getting-started.md#loom-and-react-native-versions)).

See [Getting started](website/docs/start/getting-started.md) for the Android, iOS, Metro and Jest setup.

## Try it

[`examples/loom-rn-app`](examples/loom-rn-app) is a new React Native app connected to Loom with `npx loom setup`, built against the packages in this repository. Its one screen shows the renderer it runs on, and its README walks through connecting your own new app step by step.

```sh
cd examples/loom-rn-app
yarn install
yarn android
```

For iOS, install the pods first:

```sh
yarn pods
yarn ios
```

[`examples/loom-expo-app`](examples/loom-expo-app) is the same for Expo: a new Expo app connected with the config plugin and `npx expo prebuild`. Its README walks through connecting a new Expo app.

[`examples/loom-example-library`](examples/loom-example-library) is a native library that supports Fabric and Loom from one codebase.

## Test apps

[`apps/`](apps) holds the apps Loom is tested with while it is developed:

- [`apps/loom-test-app`](apps/loom-test-app): smoke tests and manual feature work.
- [`apps/loom-compat-app`](apps/loom-compat-app): third-party React Native libraries running on Loom.
- [`apps/loom-bench-app`](apps/loom-bench-app): rendering and startup benchmarks against stock React Native.

They use npm and build against the packages in this repository. [Contributing](CONTRIBUTING.md) covers working on Loom with them.

## Status

Alpha. Android and iOS are supported.

## License

MIT, see [LICENSE](LICENSE). Files under `packages/react-native-loom/src/` are derived from React Native (MIT, Meta Platforms, Inc. and affiliates).

Loom is not affiliated with Meta. React Native is a trademark of Meta Platforms, Inc.

<!-- Repository: https://github.com/streetwriters/Loom -->
