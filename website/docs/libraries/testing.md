# Testing and versioning

## Testing

- Run the example screen: `apps/loom-test-app` of the Loom repository with `--es scenario example` on Android
  (`-scenario example` on iOS). It prints `[example] {...}` with the renderer, a frame
  measured from native, the result of `setOpacity` and the frame count.
- Run the native values check: the same screen publishes a source from a C++ thread, binds a view to it
  and logs `[example-sources] {...}` (the published value, the value of an expression read in C++, and the view's
  width over time, which moves with no JavaScript).
- Run the driver: the `anim-loom-api` screen of the Loom repository's `apps/loom-bench-app` animates 60 views with
  `animate()` and logs `[bench] anim-loom-api started=...`; `started=false` means the renderer
  offered no animation backend.
- Run the Loom tab: `apps/loom-rntester` has a `LOOM` module per feature area. `node scripts/run-examples.mjs --tab loom
  <android|ios> <stock|loom> <out dir>` opens every example, and `node scripts/loom-coverage.mjs` checks that every export,
  prop, setting and documented heading has an example. Each example declares a pass rule: `parity` (it matches its React
  Native twin), `baseline` (it matches a recorded Loom baseline) or `fallback` (it renders without errors on the stock flavor).
- Build the library both ways: with `loom.renderer=true` (the Loom branch) and with
  `loom.renderer=false` (stock React Native, the Fabric branch).
- A Loom build with `loom.renderer=false` defines `LOOM_RENDERER` as `0`; a stock build has no
  header. Test both.

## Versioning

`LOOM_API_VERSION` versions Loom's own API, never React Native's. Each Loom release supports exactly
one React Native minor, with the same minor number (packaging enforces it), so the
API version does not move with React Native.

- An addition raises the version and keeps the minimum (`LOOM_API_MIN_SUPPORTED_VERSION`), so
  libraries built against an older version keep working; check `LOOM_API_VERSION >= n` for what you
  use. The `Renderer` handle holds only a pointer to its instance, so adding methods never changes its
  size or layout.
- An incompatible change raises the minimum too. Every version is listed in `react/renderer/LoomConfig.h`;
  the first is 1.
- Check the version you compile against with a `static_assert`. `Renderer::from` also checks it at
  run time: a library compiled against an API this Loom no longer provides gets `std::nullopt` (and
  one log line), and takes its Fabric path instead of misbehaving.
