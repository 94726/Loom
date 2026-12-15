---
aside: false
---

# Differences from Fabric

This page lists every deliberate difference between the Loom JS renderer and `ReactFabric`. Read it when something behaves differently after the switch.

| Behavior                                                  | `ReactFabric`                                                                          | Loom JS renderer                                                                                                                        |
| --------------------------------------------------------- | -------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------- |
| Event listeners, when React Native's `enableNativeEventTargetEventDispatching` flag is off | Updated while React renders, so a handler from a render that has not committed can run | Read from the props of the last commit                                                                                                  |
| `concurrentRoot` argument of `render`                     | Honored                                                                                | Ignored: every root is concurrent                                                                                                       |
| Hidden text (`Activity`, `Suspense` fallbacks)            | Throws `Not yet implemented`                                                           | Hidden                                                                                                                                  |
| Portals                                                   | Accepted for any root tag                                                              | The target must be the root tag of the root that renders the portal                                                                     |

A registered style (an object returned by `StyleSheet.create`) must not be mutated afterwards. In
development it is frozen, as on `ReactFabric`; in production a later mutation is not seen. A portal into another root is not supported; development builds log an error naming both roots.

## Known limits

- The Loom JS renderer is pinned to React @@react@@ and `react-reconciler` @@reconciler@@. Another React Native
  or React version needs the matching Loom release line.
