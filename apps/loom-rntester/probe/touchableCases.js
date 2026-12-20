// Touchable wrappers around a View with static children, side by side: the native dump of each shows whether the wrapper
// keeps its view. Rendered over the app by `<scheme>://probe/touchable`.
import * as React from 'react';
import {Pressable, Text, TouchableWithoutFeedback, View} from 'react-native';

const body = label => [
  <View key="a">
    <Text>{label}</Text>
  </View>,
  <View key="b" style={{flexDirection: 'row'}}>
    <Text>{label}-row</Text>
  </View>,
];

export function TouchableCases() {
  const noop = () => {};
  return (
    <View style={{position: 'absolute', top: 100, left: 0, width: 300, backgroundColor: 'white'}}>
      <TouchableWithoutFeedback onPress={noop}>
        <View>{body('touchable')}</View>
      </TouchableWithoutFeedback>
      <View accessible>{body('accessible')}</View>
      <View onClick={noop}>{body('onclick')}</View>
      <Pressable onPress={noop}>
        <View>{body('pressable')}</View>
      </Pressable>
      <View focusable={false} accessible accessibilityState={{busy: undefined}}>
        {body('state')}
      </View>
    </View>
  );
}
