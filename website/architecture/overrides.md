# Overrides model

Loom isn't a fork of React Native. It is a package that lists every React Native file it changes,
applies those changes on top of the unmodified `react-native` from npm, and checks them against it.
This page explains that list and the commands built on it. It is for people changing Loom itself.

## The list

`packages/react-native-loom/overrides.json` names the React Native version it targets and one entry
per file:

```json
{
  "upstream": {"package": "react-native", "minor": "@@rn@@", "version": "@@rnfull@@", "supported": ["@@rnfull@@"]},
  "overrides": [
    {"type": "patch", "file": "Libraries/Components/View/View.js", "area": "js-renderer", "layer": "core",
     "baseHash": "dd100d02b96a665bc16773bc5b68f01007a11680803046c598610a19ff134f7e"},
    {"type": "platform", "file": "Libraries/Core/setUpJankReporter.js", "area": "threading", "layer": "core"}
  ]
}
```

| Type | Means | The file in `src/` |
|---|---|---|
| `patch` | An upstream file with Loom's edits | A full copy, edits included. `baseHash` is the sha256 of the pristine npm file it was made from |
| `platform` | A file only Loom has | The file |
| `delete` | An upstream file Loom removes | None |
| `test` | A unit test npm doesn't ship, kept for CI | The test |

`src/` mirrors React Native's package paths, so `src/Libraries/Components/View/View.js` is the
override of `react-native/Libraries/Components/View/View.js`.

## Yoga overrides

Loom keeps its Yoga nodes and their layout caches across commits, where Fabric clones each node for every commit and
so starts from empty caches. Two overridden Yoga files carry that difference: `config/Config.h` adds a live-tree flag
that only Loom's own configs set, and `algorithm/CalculateLayout.cpp` reuses what an earlier pass measured only for
the exact same request. A live tree also rounds every node to the pixel grid from its unrounded layout, as the layout Fabric computes for a node it clones, and rounds again only what moved or was laid out: `Node.h` and `Node.cpp` mark a node, and the owners above it, whenever a pass writes its layout, so the rounding pass visits only marked subtrees and clears the marks as it goes. Any other Yoga user in the process keeps upstream behaviour. Three upstream Yoga bugs are fixed the same way: the measure cache compared a margin-adjusted size with an unadjusted one, `space-around` over no in-flow children divided by zero, and a baseline read the unpositioned children of a measure pass. They are listed in [Fabric bugs Loom does not have](/docs/compatibility/fabric-bugs), and `src/ReactCommon/yoga/CHANGES.md` has one row for every Yoga change.

## Building the tree an app runs

```sh
npx loom materialize
```

This writes `node_modules/.loom/react-native`, a copy of the pristine `node_modules/react-native`
with the overrides applied. A `.loom-stamp.json` in it makes the next run a no-op while nothing
changed. `node_modules/react-native` itself is never modified. It stays the merge base, and the tree
`loom validate` hashes against.

`materialize` refuses to run when `loom validate` fails, which happens when:
- **the version is wrong:** the installed React Native isn't the one in `upstream.version`;
- **upstream moved:** an upstream file no longer matches its `baseHash`, so the patch was made
  against something else;
- **a `platform` file now exists upstream,** so it would silently replace React Native's;
- **`src/` has files that aren't listed.**

The overrides patch React-Core and ReactAndroid sources, so an app can't use React Native's own
prebuilt core binaries. Loom publishes a prebuilt core of its own, one per build type, and uses it
by default. Building the materialized tree instead is for developing Loom itself.

## Upgrading and measuring

```sh
loom upgrade --to @@rn@@.1 --dry-run     # report what each patch's 3-way merge would do
loom upgrade --to @@rn@@.1               # merge every patch onto the new upstream file
loom status                            # what Loom carries, by area
```

```text
react-native@@@rnfull@@: 370 overrides

area               files    +lines   -lines  types
renderer-core         66     40920        0  patch:1 platform:65
js-renderer           63     17534       97  patch:11 platform:52
lists                 36     14077      237  patch:4 platform:32
mounting              23      8571      169  patch:14 platform:8 test:1
...
```

Taking an upstream fix is a version bump and `loom upgrade`, not a fork rebase. `loom status` is
the measure of the patch surface: a smaller `patch` count is less to merge on each upgrade.
