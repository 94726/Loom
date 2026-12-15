# Frames and the immutable tree

## Why Fabric keeps an immutable tree, and what Loom does instead

Fabric's shadow tree is immutable. React Native's documentation gives the reason as thread safety:
React commits, layout and native state updates can run on different threads, and an immutable tree
lets them do so without sharing a mutable structure.

- **An update builds a new tree.** Fabric clones the changed node and every ancestor up to the root,
  shares the nodes that did not change, and lays out the new tree.
- **Threads work on their own copies, and one commit wins.** Several threads can build and lay out
  their own copy at the same time. A commit is published only if no other commit was published since it
  started. One that lost is built again from the newer tree, so its work is repeated.
- **Mounting is a diff.** Fabric compares the previous tree with the new one to find what to mount.
- **The cost is paid on every update.** Clones along the path to the root, the layout of the copy, a
  diff and extra memory. The repeated work comes on top, only when two commits collide.

Loom is thread safe too, by a different route. It keeps one mutable tree and computes one commit at a
time. A commit updates the nodes that changed, lays out what needs it and hands the UI thread one batch
of view operations. Other threads read the tree between commits, so none of them sees a half-updated
tree, and the UI thread never waits for the worker. There are no ancestor clones, no immutable-tree diff, and no
commit is ever built twice.

The trade-off is small. Loom does not compute two commits at once, and a thread that needs the tree
can wait for the one commit being computed, because there is no earlier version to read instead. For an
app this mostly does not matter.

What does change is anything built on having both trees. Reanimated's layout animations work on
Fabric by rewriting its mount transactions, so Loom gives them an adapter
([Reanimated](/docs/motion/reanimated)). Libraries that reach into Fabric's shadow nodes, state or
commit hooks go through the [compatibility layer](/docs/libraries/contracts), and are the ones to test in your own
app. [Differences from Fabric](/docs/rendering/differences) lists every deliberate difference.

## How a frame is woven

Both renderers start from the same thing: React calling the renderer's host functions
(`createNode`, `cloneNode…`, `appendChild`, `completeRoot`) as it commits. What happens next
differs.

<LoomDiagram name="pipeline" />

- **Fabric** clones the changed nodes and their ancestors, lays out the new tree, then diffs it
  against the previous one to find out what to mount.
- **Loom** updates only the nodes React changed, lays them out, and emits the view operations
  directly, so there is no clone-and-diff step. Only the props that changed reach the platform views,
  applied in one call per commit.
