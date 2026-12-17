---
aside: false
---

# Choosing a renderer

The Loom JS renderer is on by default. This page shows how to bundle React Native's renderer instead, how to check which renderer is
running, and how to compare the two. You need Loom installed first
([Getting started](/docs/start/getting-started)).

## The setting

The JS renderer is chosen when the app is bundled, and only that one is in the bundle. Loom's
Metro integration bundles the Loom JS renderer unless the app asks for `fabric` (React Native's
renderer):

```js
// metro.config.js
module.exports = withLoom(config, __dirname, {jsRenderer: 'fabric'});
```

<!--expo-->
With Expo, set it in the config plugin, which writes that option when it adds `withLoom`:

```json
["react-native-loom", {"jsRenderer": "fabric"}]
```
<!--/expo-->

`npx loom setup --js-renderer fabric` sets it in a bare app. The `setup` command<!--expo--> and the plugin<!--/expo--> add `withLoom` once: to change the renderer later, edit the `withLoom` line. A
`LOOM_JS_RENDERER` environment variable sets it for one bundle without editing the file. When every native project sets `loom.renderer` to `false`, the bundle uses React's renderer without any of this.

## Checking which one runs

```js
import {Loom} from 'react-native-loom';

console.log(Loom.jsRenderer); // 'loom' or 'fabric'
```

## Requirements

The Loom JS renderer runs React @@react@@ through its own copy of React's reconciler. Loom's Metro
integration checks the versions when it bundles and fails the build with a message when they don't
match. It also requires the `scheduler` package to resolve to its React Native build, which is the
default in a React Native app.

## Comparing the two renderers

Each renderer needs its own build: bundle one with the default and one with `jsRenderer: 'fabric'`.
