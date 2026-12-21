import * as React from 'react';
import {Button, Platform, Text, View} from 'react-native';
import {Loom} from 'react-native-loom';

// Module 1, renderer basics. Every example runs in every flavor; under stock it shows the fallback values.
const box = {width: 120, height: 40, backgroundColor: '#4a90d9'};

function Row({id, label, value}) {
  return (
    <Text testID={id}>
      {label}: {String(value)}
    </Text>
  );
}

function RendererInfo() {
  return (
    <View testID="loom-renderer-info">
      <Row id="info-renderer" label="renderer" value={Loom?.renderer ?? 'fabric'} />
      <Row id="info-js-renderer" label="jsRenderer" value={Loom?.jsRenderer ?? 'fabric'} />
      <Row id="info-js-fold" label="jsFold" value={Loom?.jsFold ?? false} />
      <Row id="info-main-thread" label="jsOnMainThread" value={Loom?.jsOnMainThread ?? false} />
      <Row id="info-worker" label="worker" value={Loom?.worker ?? false} />
      <Row id="info-version" label="version" value={Loom?.version ?? 'none'} />
    </View>
  );
}

function MeasureExample() {
  const ref = React.useRef(null);
  const parent = React.useRef(null);
  const [out, setOut] = React.useState('');
  const run = () => {
    ref.current.measure((x, y, w, h, px, py) => setOut(s => `${s}measure ${x},${y},${w},${h},${px},${py}\n`));
    ref.current.measureInWindow((x, y, w, h) => setOut(s => `${s}window ${x},${y},${w},${h}\n`));
    ref.current.measureLayout(parent.current, (x, y, w, h) => setOut(s => `${s}layout ${x},${y},${w},${h}\n`));
  };
  return (
    <View testID="loom-measure-root">
      <View ref={parent} style={{padding: 10}} collapsable={false}>
        <View ref={ref} testID="measured" style={box} collapsable={false} />
      </View>
      <Button testID="measure-run" title="Measure" onPress={run} />
      <Text testID="measure-out">{out}</Text>
    </View>
  );
}

function SetNativeProps() {
  const ref = React.useRef(null);
  const [renders, setRenders] = React.useState(0);
  return (
    <View testID="loom-set-native-props-root">
      <View ref={ref} testID="native-target" style={box} collapsable={false} />
      <Button
        testID="native-apply"
        title="Set native props"
        onPress={() => ref.current.setNativeProps({style: {backgroundColor: '#d94a4a', opacity: 0.5, width: 200}})}
      />
      <Button testID="native-render" title="Render" onPress={() => setRenders(n => n + 1)} />
      <Text testID="native-renders">renders: {renders}</Text>
    </View>
  );
}

function OnLayout() {
  const [wide, setWide] = React.useState(false);
  const [events, setEvents] = React.useState([]);
  return (
    <View testID="loom-on-layout-root">
      <View
        testID="layout-target"
        style={{...box, width: wide ? 240 : 120}}
        onLayout={e => setEvents(list => [...list, `${Math.round(e.nativeEvent.layout.width)}x${Math.round(e.nativeEvent.layout.height)}`])}
      />
      <Button testID="layout-toggle" title="Toggle width" onPress={() => setWide(w => !w)} />
      <Text testID="layout-events">{events.join(' | ')}</Text>
      <Text testID="layout-count">{events.length}</Text>
    </View>
  );
}

function DisplayModes() {
  const [mode, setMode] = React.useState('flex');
  const next = {flex: 'none', none: 'contents', contents: 'flex'};
  return (
    <View testID="loom-display-root">
      <View testID="display-parent" style={{flexDirection: 'row', backgroundColor: '#eee', padding: 4}}>
        <View testID="display-switch" style={{display: mode, backgroundColor: '#ccc', padding: 4}}>
          <View testID="display-child-a" style={{width: 30, height: 30, backgroundColor: '#4a90d9'}} />
          <View testID="display-child-b" style={{width: 30, height: 30, backgroundColor: '#d94a4a'}} />
        </View>
        <View testID="display-sibling" style={{width: 30, height: 30, backgroundColor: '#4ad94a'}} />
      </View>
      <Button testID="display-next" title={`display: ${mode}`} onPress={() => setMode(next[mode])} />
    </View>
  );
}

function UrgentUpdate() {
  const [count, setCount] = React.useState(0);
  const [log, setLog] = React.useState('');
  return (
    <View testID="loom-urgent-root">
      <Text testID="urgent-count">{count}</Text>
      <Button
        testID="urgent-press"
        title="Press"
        onPress={() => {
          const t = global.performance.now();
          setCount(c => c + 1);
          requestAnimationFrame(() => setLog(`first frame after press: ${Math.round(global.performance.now() - t)} ms`));
        }}
      />
      <Text testID="urgent-log">{log}</Text>
    </View>
  );
}

function LargeUpdate({count}) {
  const [tick, setTick] = React.useState(0);
  const [ms, setMs] = React.useState('');
  const [mounted, setMounted] = React.useState(false);
  const run = () => {
    const t = global.performance.now();
    setMounted(true);
    setTick(n => n + 1);
    requestAnimationFrame(() => setMs(`${Math.round(global.performance.now() - t)} ms`));
  };
  return (
    <View testID={`loom-large-${count}-root`}>
      <Button testID={`large-${count}-run`} title={`Mount / update ${count}`} onPress={run} />
      <Button testID={`large-${count}-clear`} title="Unmount" onPress={() => setMounted(false)} />
      <Text testID={`large-${count}-ms`}>{ms}</Text>
      <Text testID={`large-${count}-tick`}>{tick}</Text>
      <View testID={`large-${count}-list`} style={{flexDirection: 'row', flexWrap: 'wrap', height: 120, overflow: 'hidden'}}>
        {mounted
          ? Array.from({length: count}, (_, i) => (
              <View key={i} style={{width: 6, height: 6, margin: 1, backgroundColor: (i + tick) % 2 ? '#4a90d9' : '#d94a4a'}} />
            ))
          : null}
      </View>
    </View>
  );
}

function StyleMistake() {
  return (
    <View testID="loom-style-root">
      <View testID="style-unknown" style={{width: 40, height: 40, notAStyleKey: 1, backgroundColor: '#4a90d9'}} />
      <Text testID="style-note">An unknown style key is ignored, with React Native's own warning.</Text>
    </View>
  );
}

function PointerEvents() {
  const [log, setLog] = React.useState('');
  return (
    <View testID="loom-pointer-root">
      <View
        testID="pointer-outer"
        style={{width: 160, height: 80, backgroundColor: '#ddd', padding: 20}}
        onPointerDown={() => setLog(s => `${s}outer `)}>
        <View testID="pointer-none" pointerEvents="none" style={{...box, width: 80}} onPointerDown={() => setLog(s => `${s}inner `)} />
      </View>
      <Text testID="pointer-log">{log}</Text>
    </View>
  );
}

const examples = [
  {name: 'renderer-info', title: 'LOOM: renderer info', description: 'Loom build info: renderer, jsRenderer, jsFold, thread, worker and version.', render: RendererInfo},
  {name: 'measure', title: 'LOOM: measure, measureInWindow, measureLayout', render: MeasureExample},
  {name: 'set-native-props', title: 'LOOM: setNativeProps', render: SetNativeProps},
  {name: 'on-layout', title: 'LOOM: onLayout', render: OnLayout},
  {name: 'display-modes', title: 'LOOM: display flex, none and contents', render: DisplayModes},
  {name: 'urgent-update', title: 'LOOM: urgent update', render: UrgentUpdate},
  {name: 'large-update-1k', title: 'LOOM: 1k nodes mount and update', render: () => <LargeUpdate count={1000} />},
  {name: 'large-update-5k', title: 'LOOM: 5k nodes mount and update', render: () => <LargeUpdate count={5000} />},
  {name: 'style-mistake', title: 'LOOM: style mistakes warn as in React Native', render: StyleMistake},
  {name: 'pointer-events', title: 'LOOM: pointerEvents none', platform: undefined, render: PointerEvents},
];

export default {
  moduleKey: 'LoomRenderer',
  title: 'LOOM Renderer',
  description: 'Which renderer runs, and that host components behave as in React Native.',
  category: 'Loom',
  examples: examples.filter(e => e.platform == null || e.platform === Platform.OS),
};
