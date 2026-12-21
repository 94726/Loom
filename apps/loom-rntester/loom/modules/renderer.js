import * as React from 'react';
import {Text, View} from 'react-native';
import {LoomBuildInfo} from 'react-native-loom';

// Module 1, renderer basics. Target: as many examples as RNTester's ViewExample (see the plan's Depth section).
function RendererInfo() {
  return (
    <View testID="renderer-info">
      <Text testID="renderer-info-renderer">{String(LoomBuildInfo?.renderer)}</Text>
    </View>
  );
}

export default {
  moduleKey: 'LoomRenderer',
  title: 'Loom: renderer',
  description: 'Which renderer runs, and that host components behave as in React Native.',
  category: 'Loom',
  examples: [
    {
      name: 'renderer-info',
      title: 'Renderer checks',
      description: 'LoomBuildInfo: renderer, jsRenderer, jsOnMainThread, worker, version.',
      render: RendererInfo,
    },
  ],
};
