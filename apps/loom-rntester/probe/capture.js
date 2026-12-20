// Keeps the component provider RNTesterApp is registered with, so index.js can register it again wrapped.
import {AppRegistry} from 'react-native';

export const registered = {};
const register = AppRegistry.registerComponent;
AppRegistry.registerComponent = (name, provider, ...rest) => {
  registered[name] = provider;
  return register.call(AppRegistry, name, provider, ...rest);
};
