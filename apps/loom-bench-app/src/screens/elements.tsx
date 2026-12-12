// elements: custom host elements registered in React Native's own view config registry, styled by a small `css` prop of their own, alone and together
// with React Native's `style`. Logs each element's laid-out size, then again after the `css` values change.
import React, {useEffect, useState} from 'react';
import {LayoutChangeEvent, Text, TextProps, View} from 'react-native';
import {defineProp} from 'react-native-loom';
// @ts-expect-error untyped React Native internal
import * as ViewConfigRegistry from 'react-native/Libraries/Renderer/shims/ReactNativeViewConfigRegistry';
import {Screen, useScreenReady} from '../components/common';
import {log} from '../bench/probe';

const camel = (name: string) => name.trim().replace(/-([a-z])/g, (_, c: string) => c.toUpperCase());

/** `'padding: 8; background-color: teal'` as style keys; plain numbers become numbers. */
function parseCss(css: string) {
  const style: Record<string, string | number> = {};
  for (const rule of css.split(';')) {
    const colon = rule.indexOf(':');
    if (colon > 0) {
      const value = rule.slice(colon + 1).trim();
      style[camel(rule.slice(0, colon))] = /^-?\d+(\.\d+)?$/.test(value) ? Number(value) : value;
    }
  }
  return style;
}

/** Registers `name` as a host element that mounts as the native view `base` mounts as, with its props. */
function element<P>(name: string, base: string, {style = true} = {}): React.FC<P & {children?: React.ReactNode}> {
  try {
    ViewConfigRegistry.register(name, () => {
      const config = ViewConfigRegistry.get(base);
      const validAttributes = {...config.validAttributes};
      if (!style) {
        delete validAttributes.style;
      }
      return {...config, validAttributes};
    });
  } catch {
    // Registered when this module ran before (Fast Refresh).
  }
  return name as unknown as React.FC<P & {children?: React.ReactNode}>;
}

const Div = element<React.ComponentProps<typeof View> & {css?: string; cssImportant?: string}>('div', 'RCTView');
const Span = element<TextProps & {css?: string}>('span', 'RCTText');
const Box = element<Omit<React.ComponentProps<typeof View>, 'style'> & {css?: string}>('box', 'RCTView', {style: false});
defineProp('css', {on: ['div', 'span', 'box'], expand: parseCss});
defineProp('cssImportant', {on: 'div', expand: parseCss, precedence: 'above'});

const sizes: Record<string, string> = {};
const logged = (id: string) => (e: LayoutChangeEvent) => {
  const {width, height} = e.nativeEvent.layout;
  sizes[id] = `${Math.round(width)}x${Math.round(height)}`;
};

export function ElementsScreen() {
  const [step, setStep] = useState(0);
  useScreenReady('elements', true);

  useEffect(() => {
    const first = setTimeout(() => {
      log(`[bench] elements ${JSON.stringify({step: 0, sizes})}`);
      setStep(1);
    }, 1500);
    return () => clearTimeout(first);
  }, []);
  useEffect(() => {
    if (step === 1) {
      const next = setTimeout(() => log(`[bench] elements ${JSON.stringify({step: 1, sizes})}`), 1000);
      return () => clearTimeout(next);
    }
  }, [step]);

  const wide = step === 0 ? 120 : 160;
  return (
    <Screen>
      <View style={{padding: 16, gap: 12}}>
        {/* css alone, around React Native children. */}
        <Div css="padding: 12; background-color: #2a9d8f; border-radius: 10" onLayout={logged('alone')}>
          <Text style={{color: 'white'}}>div styled by css</Text>
        </Div>
        {/* css under style: style wins where both set a key (blue, 60 high), css gives the rest (width). */}
        <Div
          css={`width: ${wide}; height: 40; background-color: red; border-radius: 6`}
          style={{backgroundColor: '#264653', height: 60}}
          onLayout={logged('merged')}
        />
        {/* cssImportant over style: green and 30 high, whatever style says. */}
        <Div
          cssImportant={`background-color: #6a994e; height: ${step === 0 ? 30 : 36}`}
          style={{backgroundColor: 'blue', width: 100, height: 80}}
          onLayout={logged('important')}
        />
        {/* box takes no style: only its css lays it out (80x30, purple). */}
        <Box
          css={`width: ${step === 0 ? 80 : 90}; height: 30; background-color: #7b2cbf`}
          // @ts-expect-error Box takes no style
          style={{width: 300, height: 100, backgroundColor: 'yellow'}}
          onLayout={logged('nostyle')}
        />
        {/* A Text element styled by css and style together. */}
        <Text>
          <Span css="font-weight: bold; color: #e76f51">span css</Span>
          <Span css="color: red" style={{color: '#023047'}}> span style wins</Span>
        </Text>
        {/* An element inside a View, a View inside an element. */}
        <View style={{flexDirection: 'row', gap: 8}}>
          <Div css="flex: 1; height: 24; background-color: #e9c46a" onLayout={logged('flex1')} />
          <Div css="flex: 2; height: 24; background-color: #f4a261" style={{borderRadius: 12}} onLayout={logged('flex2')}>
            <View style={{flex: 1, margin: 4, backgroundColor: 'white', borderRadius: 8}} />
          </Div>
        </View>
      </View>
    </Screen>
  );
}
