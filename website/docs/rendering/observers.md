# Resize, intersection and mutation observers

`ResizeObserver`, `IntersectionObserver` and `MutationObserver` work on Loom with the API React Native gives them. React Native ships them turned off, and Loom keeps that default: turn on the ones the app uses. An app that observes nothing pays nothing for them.

## Turn them on for Android

Override React Native's feature flags in `MainApplication.kt`, right after `loadReactNative`:

```kotlin
import com.facebook.react.internal.featureflags.ReactNativeFeatureFlags
import com.facebook.react.internal.featureflags.ReactNativeFeatureFlagsOverrides_RNOSS_Stable_Android
import com.facebook.react.internal.featureflags.ReactNativeFeatureFlagsProvider

override fun onCreate() {
  super.onCreate()
  loadReactNative(this)
  ReactNativeFeatureFlags.dangerouslyForceOverride(
      object : ReactNativeFeatureFlagsProvider by ReactNativeFeatureFlagsOverrides_RNOSS_Stable_Android() {
        override fun enableResizeObserverByDefault() = true
        override fun enableIntersectionObserverByDefault() = true
        override fun enableMutationObserverByDefault() = true
      })
}
```

## Turn them on for iOS

Add an Objective-C++ file to the app and call it from Swift after the `RCTReactNativeFactory` is created and before `startReactNative`:

```objc
#import <react/featureflags/ReactNativeFeatureFlags.h>
#import <react/featureflags/ReactNativeFeatureFlagsOverridesOSSStable.h>

class ObserverFlags : public facebook::react::ReactNativeFeatureFlagsOverridesOSSStable {
 public:
  bool enableResizeObserverByDefault() override { return true; }
  bool enableIntersectionObserverByDefault() override { return true; }
  bool enableMutationObserverByDefault() override { return true; }
};

@implementation Observers
+ (void)enable
{
  facebook::react::ReactNativeFeatureFlags::dangerouslyForceOverride(std::make_unique<ObserverFlags>());
}
@end
```

## When entries arrive

- `ResizeObserver` reports in the same JavaScript task as the commit that changed the size, after layout and before the frame. JavaScript waits for the layout Loom computes on its worker, only while something is observed.
- `IntersectionObserver` reports after the views have mounted, and again when a scroll view around a target moves.
- `MutationObserver` reports in a microtask after a React commit that added or removed children.

## Differences from Fabric

**A target its scroll view hides completely is not intersecting.** Fabric reports `isIntersecting: true` with an empty rectangle at the top left of the screen when a `0` threshold is used and the target is inside the window but cut off by an ancestor.

**Changing a string is not a child mutation.** Fabric replaces the text node, so it reports the old one removed and a new one added. Loom updates the text in place, as React does on the web.

**Observers are called in the order they were created.** Fabric's order is not defined for `MutationObserver`.
