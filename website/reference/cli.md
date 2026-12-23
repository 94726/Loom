# CLI

The `loom` command ships with `react-native-loom`. Apps use it to check the install and to collect
bundled snapshots; Loom's maintainers use it to manage the overrides. Run it with `npx loom`.

## App commands

Run these from your app's root.

### `loom setup`

Configures a bare React Native app for Loom: the Android, iOS, Metro, React Native CLI and Babel
files, the build switches and the JS renderer setting, then optionally `pod install`.<!--expo--> Expo apps use the
[config plugin](/reference/expo-plugin) instead.<!--/expo-->

```sh
npx loom setup
```

It first checks that the installed `react-native` minor matches this Loom release, then asks where
JavaScript should run. Each edit looks for one anchor in its file (the `react {}` block, the
`module.exports` statement, `</application>`, and so on) and changes only that, so files that differ
from React Native's template work too. A step whose anchor is missing changes nothing and prints the
edit to make by hand with a docs link. The JS renderer setting goes in the `Info.plist` of the Xcode
project's app target. Every step is idempotent. It exits with 0 when everything is set
up, and 2 when a step needs a manual edit.

Options:

- **`--js main|background`**: where JavaScript runs, without asking.
- **`--js-renderer loom|fabric`**: the JS renderer. Default `loom`.
- **`--yes`**: take the defaults without asking, and run `pod install`.
- **`--skip-pods`**: don't run `pod install`.
- **`--dry-run`**: report what would change, and write nothing.
- **`--help`**: print the commands and options, and run nothing. Every `loom` command takes it.

### `loom doctor`

Checks the app and writes nothing. It reports whether the installed `react-native` is one this Loom supports, whether each feature package's supported Loom range includes the installed Loom, whether `android/build.gradle` meets what the installed `react-native` itself requires (`compileSdk`, `minSdk`, build tools, NDK, read from its own `gradle/libs.versions.toml`), whether Yarn's Plug'n'Play is in the way, and whether each step of `loom setup` is applied. Each problem comes with what to do about it. It exits 1 when there is a problem, so CI can run it.

```sh
$ npx loom doctor
✗ Versions: react-native 0.80.0 is not supported by Loom @@rn@@.0 (it supports react-native @@rn@@.0)
    Upgrade react-native to @@rn@@.0, or install the Loom release made for react-native 0.80 if one is published.
```

Upgrading React Native itself is up to the app: Loom runs on the React Native you install and does not change the app's Gradle or Xcode setup.

### `loom check-apk <file.apk>`

Reads the native libraries inside a built APK and lists every C++ and Yoga name one of them needs that no library of the app has. A library compiled with the app would already have failed to link; one that ships already compiled fails only when the app loads it, and this finds it before the app runs. It needs no device and no NDK, and exits 1 when a name is missing, so CI can run it on the release build.

```sh
$ npx loom check-apk android/app/build/outputs/apk/release/app-release.apk
✓ arm64-v8a: every native name is there
```

On iOS the same problem shows up when the app is linked.

### `loom validate`

Checks Loom's overrides against the installed `react-native`: the version matches, and every file
Loom patches is the one its patch was made from.

```sh
$ npx loom validate
loom: 370 overrides valid
```

Run it after installing or upgrading, or when a build fails in React Native's own files.
`--listing` checks only that every file in Loom's `src/` is listed in `overrides.json`, and needs
no `react-native`.

### `loom materialize`

Builds `node_modules/.loom/react-native`: the installed `react-native` with Loom's overrides
applied. The Gradle, CocoaPods and Metro integrations run it for you, so you rarely need it.

```sh
$ npx loom materialize
loom: node_modules/.loom/react-native is up to date
```

Options:

- **`--force`**: rebuild even when the tree is up to date.
- **`--out <dir>`**: write the tree somewhere else.

### `loom snapshot pull`

Copies the snapshots a debug build captured and writes the `manifest.json` that bundled snapshots
need ([Bundled snapshots](/docs/startup/bundled)).

```sh
npx loom snapshot pull --platform android --out loom-snapshots
npx loom snapshot pull --platform ios --out loom-snapshots --app-id com.example.app
npx loom snapshot pull --platform android --out loom-snapshots --sizes 360x800,411x915
```

Options:

- **`--platform android|ios`**, required: Android reads the files with `adb run-as`, so the build must
  be debuggable; iOS reads the booted simulator's app container.
- **`--out <dir>`**, required: where the files and `manifest.json` go.
- **`--device <id>`**: the device or simulator, when more than one is connected.
- **`--app-id <id>`**: the application ID or bundle ID, when it can't be read from the project.
- **`--sizes WxH,...`**, Android only: capture at each window size first, and warn about props that
  depend on the window.

It warns about every plain snapshot it finds, because a plain snapshot shows the content of the
account it was captured on.

### `loom snapshot diff`

Lists the props that differ between two captures of one screen at different window sizes. These are
values your code computed from the window, which a bundled snapshot will show wrongly on other sizes
until JavaScript replaces them.

```sh
npx loom snapshot diff loom-snapshots/360x800 loom-snapshots/411x915
```

The commands that maintain Loom itself are in [Maintainer commands](/architecture/maintainer-commands).
