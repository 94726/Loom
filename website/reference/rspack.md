---
outline: [2, 3]
---

# Re.Pack and Rspack

`require('react-native-loom/integration/rspack')`

An app bundled with Re.Pack uses the same `withLoom` call as a Metro app. Loom's Babel plugin (view folding, signals, list bindings), direct imports, lazy imports, the JS renderer and the feature packages all work as they do under Metro.

```js
// rspack.config.mjs
import * as Repack from '@callstack/repack';
import withLoom from 'react-native-loom/integration/rspack.js';

export default withLoom(
  Repack.defineRspackConfig({
    // your config
  }),
  import.meta.dirname,
);
```

`npx loom setup` finds `rspack.config.*` and makes this edit. Setup also sets `reactNativePath` in `react-native.config.js`, which Re.Pack's Gradle and Xcode bundling steps read, so keep Re.Pack's `commands` in that file.

## `withLoom`

<p class="api-meta"><code>withLoom(config, projectRoot, options?): RspackConfig</code></p>

`config` is an Rspack config, a function of Re.Pack's `env` (sync or async), a promise of one, or an array of them. `withLoom` returns the same kind of value. A config for `web` is returned unchanged.

It materializes Loom's tree and points `react-native` at it, so Re.Pack places its entry, polyfills and asset registry from the tree. It adds a loader that runs Loom's Babel plugin on source before the loaders of your own config, so it works whether the rest of the project is compiled by SWC, OXC or Babel. A rule that matched `node_modules/react-native` by path also matches the tree.

Do not add `react-native-loom/babel` to `babel.config.js` for Rspack: the loader runs it, and a second run would fold twice.

Set `resolve` with `Repack.getResolveOptions({enablePackageExports: true})`: React Native's packages route their entries through `exports`.

### `lazyImports`

Loads a module's imports on first use instead of with the module, through the `lazyImports` option of Re.Pack's `babel-swc-loader`. A loader that sets the option itself keeps its value. `{lazyImports: false}` turns it off.

<p class="api-meta"><code>boolean</code> · default <code>true</code></p>

### `directImports`

Each React Native export that the app or a library reads is imported from the module behind it, so the bundle carries only the parts of React Native in use. `{directImports: false}` keeps the index.

<p class="api-meta"><code>boolean</code> · default <code>true</code></p>

### `jsRenderer`

Which JS renderer the bundle contains: `'loom'` or `'fabric'`. See [Choosing a renderer](/docs/rendering/setup). `LOOM_JS_RENDERER` sets it for one bundle.

<p class="api-meta"><code>'loom' | 'fabric'</code> · default <code>'loom'</code></p>

### `babel`

The options of the Babel plugin, as `react-native-loom/babel` takes them in `babel.config.js`.

<p class="api-meta"><code>object</code> · default <code>{}</code></p>
