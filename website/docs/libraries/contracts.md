# What Loom presents to libraries

Libraries work on Loom unchanged, with no Loom-specific setup. Loom replaces Fabric's
shadow tree and mounting, not the interfaces libraries are written against:

- **Generated (codegen) components and view managers** mount through the same component views
  and view managers as on stock React Native.
- **Turbo Modules and Nitro modules** are untouched.
- **Fabric's C++ contracts** that libraries reach into are presented by Loom on its own tree:
  - a component whose descriptor carries its own logic (custom state, `adopt`,
    `measureContent`, a hand-written ShadowNode) gets a real ShadowNode, so its layout, state
    updates from native code and measuring behave as in Fabric;
  - that ShadowNode's code (props parsing, `adopt`, state updates, `measureContent`) runs on the
    thread that lays out the commit, as in Fabric, and may wait for the main thread: the main
    thread never waits for a commit being laid out. A main-thread read of a node a library holds
    (`measure`, its newest ShadowNode, a commit from native code) sees the last finished commit
    while the next one lays out, as Fabric reads the committed revision. On iOS with
    `loom.js=main`, JavaScript waits for its own commits on the main thread, so a measure runs on
    the main thread, as in Fabric there. On Android a measure always runs on the thread that lays
    out the commit, as Fabric always measures off the main thread there;
  - that ShadowNode's traits decide what Fabric would mount: whether the component and its
    children keep their views, and whether `measure` stops at it;
  - a component that lays out its own children (a leaf Yoga node that sizes itself to hosted
    content) measures and places them itself, as in Fabric, instead of Yoga sizing them inside it;
  - `ShadowTree::commit` from a library is applied to Loom's tree;
  - `UIManager::getNewestCloneOfShadowNode` and `getRelativeLayoutMetrics` read Loom's tree;
  - React Native's shared animation backend writes animated props straight to views.

React Native's own `Animated` runs every animation natively on Loom, including ones written with
`useNativeDriver: false`. See [Animated](/docs/motion/animated).

::: tip Think of a travel adapter
Libraries are built with Fabric-shaped plugs. Loom's wall sockets are a different shape, so Loom
keeps an adapter in every socket that a Fabric plug can use. A library plugs in exactly as before.
An adapter that nothing is plugged into costs nothing.
:::

Each of these costs nothing until a library uses it: a plain generated component gets no
ShadowNode, and an app without animations pays nothing for the animation backend.
