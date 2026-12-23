# Upgrading React Native

Each Loom release line matches one React Native minor, and Loom supports React Native 0.87 and
newer. Upgrading React Native is the app's own step; Loom runs on the version you install and
changes nothing in your Gradle or Xcode setup.

## Steps

1. Upgrade React Native with its [upgrade helper](https://react-native-community.github.io/upgrade-helper/).
2. Install the Loom release with the same minor. Feature packages have their own versions and stay as they are while the new Loom is in their supported range; update one only when `loom doctor` says so:

```sh
npm install react-native@latest react-native-loom@latest
npm install @react-native-loom/list@latest   # only when doctor reports it
```

3. Run `npx loom doctor`. It reports a React Native version this Loom does not support, a feature
   package whose supported Loom range does not include the installed Loom, and Android toolchain values React Native now asks for.
4. Run `npx loom validate`.
5. On iOS, run `pod install`<!--expo--> (Expo: run `npx expo prebuild` again instead)<!--/expo-->. Rebuild the native app and restart Metro with `--reset-cache`.

If you use the JS renderer, `react-reconciler` must be the version Loom pins. It is installed as
Loom's own dependency, and `withLoom` fails with a clear message if another copy is resolved.
Snapshots from an older app version are not reused, because the app version is part of what a
snapshot must match.

## Over-the-air updates

A bundle depends on the native build in four ways: the commit buffer format it writes, the programs the Babel plugin compiled into it (list bindings, prebuilt paint), the feature packages the app installs, and whether the build is a Loom build. Treat them as one rule.

An update bundle is safe on a binary when all of these match the bundle:

- the same Loom version (`react-native-loom` and every `@react-native-loom/*` package);
- the same set of feature packages installed;
- the same `loom.renderer` build switch.

The JS renderer choice (`jsRenderer`) and your own JavaScript can change freely, since the binary carries both renderers' native side.

Anything else needs a new binary first: upgrading Loom or React Native, adding or removing a feature package, or changing the `loom.renderer` switch.

How Loom itself follows React Native releases is described in
[Overrides model](/architecture/overrides).
