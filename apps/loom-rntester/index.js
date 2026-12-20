// The probe hook is installed before React Native loads. Registers RNTesterApp from the synced upstream sources.
import './probe/hook';
import * as React from 'react';
import {AppRegistry, Platform, View} from 'react-native';
import {registered} from './probe/capture';
import {emit, installProbe} from './probe/probe';
import {FlexBasisRepro} from './probe/flexBasisRepro';
import './upstream/js/RNTesterApp';

// `<scheme>://probe/flex-basis` shows the repro over the app, in either flavor.
const App = registered.RNTesterApp();
AppRegistry.registerComponent('RNTesterApp', () => function ProbedApp(props) {
  const [shown, setShown] = React.useState(false);
  React.useEffect(() => {
    globalThis.__showFlexBasisRepro = () => setShown(true);
    emit({label: 'ready', platform: Platform.OS});
  }, []);
  return (
    <View style={{flex: 1}}>
      <App {...props} />
      {shown ? <FlexBasisRepro onResult={emit} /> : null}
    </View>
  );
});

installProbe();
