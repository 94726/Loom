# Custom native values

For library authors: publish a value from your own native code or JavaScript so a style can follow it, in any component.

A source does not have to come from the platform. `useSource` makes one that your code, or a native
library, publishes numbers to. Each channel is a native value like `scroll.y`, so any prop can follow it
without JavaScript running per frame.

```tsx
import {useEffect} from 'react';
import {useSource} from 'react-native-loom';

function Meter({level}: {level: number}) {
  const meter = useSource('app.meter', ['level']);
  useEffect(() => {
    meter.set('level', level); // publish from JavaScript, as often as you like
  }, [level]);
  return <View style={{width: meter.level.interpolate([0, 1], [20, 220])}} />;
}
```

The name finds the source from anywhere. A native library that publishes `app.meter` (in C++:
`loom::Source::create(renderer, "app.meter", 1)->set(0, value)`) drives the same source from its own thread, with
no JavaScript at all. Use `vendor.library.thing` names so two libraries never share one by accident: a name with a
different channel count than the existing source is an error.

`source.set(channel, value)` takes a channel name or number, or an object of several
(`source.set({x: 1, y: 2})`). `source.read(channel)` gives the current value.

`source.settle(channel, {to, velocity, snap})` lets the native frame loop move a channel by itself, as a spring,
until it rests (a new `set` stops it). It is how a pan source springs to a snap point on release.

## A source per view

Scroll offsets and pans belong to a view: each view that wants one produces its own. A native library can offer the
same for its views. `defineSourceKind` names the kind, its channels and the prop a source goes in:

```tsx
import {defineSourceKind} from 'react-native-loom';

const progress = defineSourceKind('acme.video', {channels: ['time', 'duration'], prop: 'progressSource'});

function Player() {
  const source = progress.use();
  return <VideoView progressSource={source} style={{width: source.time.divide(source.duration).multiply(300)}} />;
}
```

The library's native side hears which view produces the source and publishes into it
(`loom::SourceKind::define`), see [Supporting Loom](/docs/libraries/native-values).

## Props of any library

You can bind a prop of a view from any library on npm. No change to the library is needed. The value
reaches the view as a prop update with a native commit, the way a layout length does:

```tsx
import LottieView from 'lottie-react-native';
import {asProp, useScrollSource} from 'react-native-loom';

function Check() {
  const scroll = useScrollSource();
  return (
    <>
      <ScrollView onScroll={scroll}>{/* ... */}</ScrollView>
      <LottieView
        source={require('./check.json')}
        progress={asProp(scroll.y.interpolate([0, 300], [0, 1]))}
      />
    </>
  );
}
```

The Lottie animation plays as you scroll, with the scroll offset read and the prop updated natively. The
library types its `progress` as a `number`, so `asProp` hands TypeScript the value as one; it changes nothing at
run time. It works for any number prop, and for colors with `interpolate` and color outputs
(`asProp<string>(...)`). A component that checks or
converts the prop in JavaScript first can't take one (`Text`'s `numberOfLines`). Without the Loom renderer
the prop gets its first value and stays there.
