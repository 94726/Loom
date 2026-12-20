// The probe hook is installed before React Native loads. Registers RNTesterApp from the synced upstream sources.
import './probe/hook';
import * as React from 'react';
import {AppRegistry, View} from 'react-native';
import {emit, installProbe} from './probe/probe';
import {FlexBasisRepro} from './probe/flexBasisRepro';
import './upstream/js/RNTesterApp';

// `<scheme>://probe/flex-basis` shows the repro over the app, in either flavor.
const App = AppRegistry.getRunnable('RNTesterApp').componentProvider();
AppRegistry.registerComponent('RNTesterApp', () => function ProbedApp(props) {
  const [shown, setShown] = React.useState(false);
  React.useEffect(() => {
    globalThis.__showFlexBasisRepro = () => setShown(true);
  }, []);
  return (
    <View style={{flex: 1}}>
      <App {...props} />
      {shown ? <FlexBasisRepro onResult={emit} /> : null}
    </View>
  );
});

installProbe();
