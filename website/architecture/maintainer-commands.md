# Maintainer commands

Run these inside the Loom repository ([Overrides model](/architecture/overrides)).

```sh
loom status                                  # overrides by area, lines carried
loom status --files                          # per-file divergence from upstream
loom diff View.js LoomList                   # unified diff of matching patches vs upstream
loom add Libraries/Text/Text.js --area text  # start overriding an upstream file
loom add --platform Libraries/Loom/New.js    # register a new Loom-only file
loom upgrade --to @@rn@@.1 --dry-run           # report what a 3-way merge onto a new release would do
loom upgrade --to @@rn@@.1                     # do it
loom overlay --monorepo ~/react-native       # write the overrides into a react-native checkout
loom import-fork --fork ~/react-native --base v@@rn@@.0-rc.0   # and capture its changes back
```

- **`overlay` writes the tests and benchmarks too:** the Android unit tests and the rn-tester
  benchmark screens. `--no-rn-tester` leaves the benchmarks out.
- **`overlay` leaves the feature packages out,** as the published core does: an app builds the ones it installs.
  `--with-features` adds all of this repository's, with their Android unit tests.
- **`overlay` and `import-fork` are a lossless round trip** on a clean checkout at the upstream tag.
- **`--upstream <dir>`** makes a command use that `react-native` package instead of fetching one from
  npm.
- **Template fuzz:** `LoomFoldTemplateFuzz-test.js` mounts seeded random trees with block templates off and on, decodes the real
  commit buffers and requires equal trees after every update; `LOOM_FUZZ_SEEDS=<from>-<to>` sets the seeds and
  `LOOM_FUZZ_DUMP=<dir>` writes each run's buffers. With `LOOM_HERMES_DIR` set, `loom-commit-replay-tests` (headless CMake target)
  reads those dumps through the native reader and `LoomBinding::loomCommit` into a headless renderer and compares its tree.
