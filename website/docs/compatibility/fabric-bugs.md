# Fabric bugs Loom does not have

Loom matches Fabric's output, with one exception: where Fabric or the Yoga it ships is wrong, Loom gives the correct result, so `onLayout`, `measure` and the frames on screen report real numbers. Each fix applies only to Loom's own layout trees; other Yoga users in the process keep the upstream behaviour. Loom's tests check these cases against the correct values, not against Fabric, and report them as "Fabric bug, Loom correct".

## Space-around with no in-flow children

A container with `justifyContent: 'space-around'` whose children are all `position: 'absolute'` divides its free space by zero items. Fabric reports an infinite or NaN height to `onLayout` and `measure`. Loom distributes nothing, so the container is as tall as its padding and border.

## Baseline alignment in a measure pass

In a row with `alignItems: 'baseline'`, Yoga reads the position of a child's own children to find the baseline. A measure pass never positions them, so the container's height depends on what an earlier pass left behind: a freshly laid out tree and an edited one get different heights. Loom positions the child for that pass first, so the padding above a nested baseline counts every time.

## Cached measurement with a margin

Yoga compares a margin-adjusted size with a cached size that still has the margin in it. A node with a horizontal margin and a measure function keeps an old, smaller size when its container grows. Loom compares both sides with the margin removed.

## Stale flex basis after a padding or border change

When only a flex child's padding or border changes, Fabric keeps the child's old flex basis, so the parent never sees the new padding: a column-reverse parent that is 131 high in a fresh layout stays 127 high after a flex child's `borderWidth` goes from 0 to 2. Loom clears the basis when a style changes, so the parent matches a fresh layout.

## A `PlatformColor` that resolves to nothing

On Android, a `PlatformColor` whose `resource_paths` all fail to resolve throws while the view is created: `ColorValue: None of the paths in the resource_paths array resolved to a color resource`. The exception is thrown on the UI thread and ends the app. Loom draws the colour transparent, as it does for a colour with no value, and in development it logs the same message with the component path as a `console.error`, so the bad name is still visible.

## An update sent from a view's first mount at a cold launch

On iOS, a native component can send an event while its view is first mounted, such as safe-area insets reported as its view controller appears. At a cold launch, JavaScript receives the event and React commits the props it leads to, but Fabric's layout on screen keeps the old values: a header padded by the reported top inset of 62 points stays at 0, under the status bar. The step in Fabric's mount that loses the update is not identified yet. Loom shows the committed props, so the padding appears.

## An idle Android app that wakes on every frame

React Native's Android timer manager asks for a frame, runs, and asks for the next one, whether or not the app has a timer. An app that shows a still screen wakes its main thread 60 times a second. Loom asks for a frame only when a timer is due, and otherwise sleeps until shortly before the next one. A timer still runs on the first frame after its time.

Two more loops in React Native do the same, and React Native has a flag to stop each. They are off by default, and Loom keeps that default. With both on, an idle app on Loom does not wake at all: 0 wake-ups in 10 seconds in React Native's own test app, against 604 without Loom and the same flags. Turn them on in `MainApplication.kt`, right after `loadReactNative`:

```kotlin
ReactNativeFeatureFlags.dangerouslyForceOverride(
    object : ReactNativeFeatureFlagsProvider by ReactNativeFeatureFlagsOverrides_RNOSS_Stable_Android() {
      override fun disableIdleEventDispatchFrameCallbackRearmAndroid() = true
      override fun disableIdleMountItemFrameCallbackRearmAndroid() = true
    })
```

A library that posts a frame callback of its own on every frame, such as a frame counter, keeps the app awake whatever these flags say.

## Decoded images kept when Android asks for memory

React Native never tells its image library that the system is short of memory, so an app in the background keeps every decoded image it has shown until the system ends its process. Loom drops the decoded images no view is showing when Android reports pressure: 195 MB became 146 MB in React Native's test app after a visit to its image screen. Images on screen stay as they are, and the others are decoded from the disk cache when they are needed again. An app that shares the image library with native code and creates `FrescoModule` with `clearOnDestroy = false` is left alone.
