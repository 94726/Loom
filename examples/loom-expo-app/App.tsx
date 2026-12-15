import {StatusBar, StyleSheet, Text, useColorScheme, View} from 'react-native';
import {SafeAreaProvider, SafeAreaView} from 'react-native-safe-area-context';
import {Loom} from 'react-native-loom';

export default function App() {
  const dark = useColorScheme() === 'dark';
  const theme = dark
    ? {background: '#0f1115', card: '#1a1d24', text: '#f2f3f5', muted: '#9aa0ab', border: '#2a2e37'}
    : {background: '#f6f7f9', card: '#ffffff', text: '#14161a', muted: '#5f6672', border: '#e3e5ea'};
  const on = Loom.renderer === 'loom';

  const rows: [string, string][] = [
    ['Renderer', Loom.renderer],
    ['JS renderer', Loom.jsRenderer],
    ['JavaScript thread', Loom.jsOnMainThread ? 'main' : 'background'],
  ];

  return (
    <SafeAreaProvider>
      <StatusBar barStyle={dark ? 'light-content' : 'dark-content'} />
      <SafeAreaView style={[styles.root, {backgroundColor: theme.background}]}>
        <Text style={[styles.title, {color: theme.text}]}>Loom Expo app</Text>
        <View style={[styles.card, {backgroundColor: theme.card, borderColor: theme.border}]}>
          <View style={styles.status}>
            <View style={[styles.dot, {backgroundColor: on ? '#2fb380' : '#e0a030'}]} />
            <Text style={[styles.statusText, {color: theme.text}]}>
              {on ? 'Running on Loom' : 'Running on Fabric'}
            </Text>
          </View>
          {rows.map(([label, value]) => (
            <View key={label} style={styles.row}>
              <Text style={[styles.label, {color: theme.muted}]}>{label}</Text>
              <Text style={[styles.value, {color: theme.text}]}>{value}</Text>
            </View>
          ))}
        </View>
      </SafeAreaView>
    </SafeAreaProvider>
  );
}

const styles = StyleSheet.create({
  root: {flex: 1, padding: 20, gap: 16},
  title: {fontSize: 32, fontWeight: '700'},
  card: {borderRadius: 14, borderWidth: StyleSheet.hairlineWidth, padding: 16, gap: 6},
  status: {flexDirection: 'row', alignItems: 'center', gap: 8, marginBottom: 6},
  dot: {width: 10, height: 10, borderRadius: 5},
  statusText: {fontSize: 17, fontWeight: '600'},
  row: {flexDirection: 'row', justifyContent: 'space-between'},
  label: {fontSize: 15},
  value: {fontSize: 15, fontWeight: '500'},
});
