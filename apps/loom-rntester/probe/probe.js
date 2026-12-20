// Oracle Probe: renderer-agnostic snapshots of what an example mounted, compared stock vs Loom by
// scripts/oracle-diff.mjs. Output is one `[oracle] <json>` line per snapshot on the JS console.
import {Linking, Platform} from 'react-native';
import {fiberRoots} from './hook';

const KEY_PROPS = ['testID', 'accessibilityLabel', 'numberOfLines', 'multiline', 'value', 'placeholder', 'editable', 'pointerEvents', 'hidden'];
const HOST_TAG = 5;
const TEXT_TAG = 6;
const eventCounts = new Map();
const eventLog = [];
const textLines = [];
let order = 0;

function hostChildren(fiber, out) {
  for (let child = fiber.child; child != null; child = child.sibling) {
    if (child.tag === HOST_TAG || child.tag === TEXT_TAG) {
      out.push(child);
    } else {
      hostChildren(child, out);
    }
  }
  return out;
}

function frameOf(node) {
  return new Promise(resolve => {
    const state = node.stateNode;
    const target = state?.measureInWindow != null ? state : state?.canonical?.publicInstance;
    if (target?.measureInWindow == null) {
      resolve(null);
      return;
    }
    target.measureInWindow((x, y, width, height) => resolve([x, y, width, height].map(v => Math.round(v * 100) / 100)));
  });
}

// What the app's JS reads of a node: measure, getBoundingClientRect (null where a value is not finite).
function measuresOf(node) {
  const state = node.stateNode;
  const target = state?.measure != null ? state : state?.canonical?.publicInstance;
  if (target?.measure == null) {
    return Promise.resolve(null);
  }
  const round = v => (typeof v === 'number' && Number.isFinite(v) ? Math.round(v * 100) / 100 : null);
  return new Promise(resolve => {
    target.measure((x, y, width, height, pageX, pageY) => {
      let rect = null;
      try {
        const r = target.getBoundingClientRect?.();
        rect = r == null ? null : [r.x, r.y, r.width, r.height].map(round);
      } catch {}
      resolve({measure: [x, y, width, height, pageX, pageY].map(round), rect});
    });
  });
}

function wrapHandlers(fiber, path) {
  const props = fiber.memoizedProps;
  if (props == null || typeof props !== 'object') {
    return;
  }
  for (const name of Object.keys(props)) {
    const handler = props[name];
    if (/^on[A-Z]/.test(name) && typeof handler === 'function' && handler.__probe !== true) {
      const wrapped = (...args) => {
        const key = path + ':' + name;
        eventCounts.set(key, (eventCounts.get(key) ?? 0) + 1);
        eventLog.push({order: order++, type: name, target: path});
        if (name === 'onTextLayout' && args[0]?.nativeEvent?.lines != null) {
          textLines.push(...args[0].nativeEvent.lines.map(l => ({path, text: l.text, x: l.x, y: l.y, width: l.width, height: l.height, ascender: l.ascender, descender: l.descender, capHeight: l.capHeight, xHeight: l.xHeight})));
        }
        return handler(...args);
      };
      wrapped.__probe = true;
      try {
        props[name] = wrapped;
      } catch {}
    }
  }
}

async function describe(fiber, path) {
  const props = fiber.memoizedProps ?? {};
  const node = {path, type: fiber.type ?? '#text'};
  if (fiber.tag === TEXT_TAG) {
    node.text = fiber.memoizedProps;
    return node;
  }
  wrapHandlers(fiber, path);
  node.frame = await frameOf(fiber);
  const measured = await measuresOf(fiber);
  if (measured != null) {
    node.measure = measured.measure;
    node.rect = measured.rect;
  }
  node.props = {};
  for (const key of KEY_PROPS) {
    if (props[key] !== undefined) {
      node.props[key] = props[key];
    }
  }
  const style = props.style;
  if (style != null) {
    node.style = JSON.stringify(style);
  }
  node.handlers = Object.keys(props).filter(name => /^on[A-Z]/.test(name)).sort();
  const children = hostChildren(fiber, []);
  node.children = [];
  for (let i = 0; i < children.length; i++) {
    node.children.push(await describe(children[i], path + '/' + i));
  }
  return node;
}

// logcat cuts a line at ~4 KB: a snapshot goes out in numbered chunks that scripts/oracle-diff.mjs reassembles.
let sequence = 0;
// Distinguishes this app process's snapshots from those of an earlier process in the same log.
const session = Math.random().toString(36).slice(2, 6);
// A chunk ends with `~`: the log stream trims trailing whitespace, which would drop a space at a chunk boundary.
// os_log truncates a message at ~1 KB.
const chunkSize = Platform.OS === 'ios' ? 400 : 3000;
// Paced: a burst of lines makes logcat drop some of them.
async function emit(snapshot) {
  const text = JSON.stringify(snapshot);
  const id = session + ++sequence;
  const count = Math.ceil(text.length / chunkSize);
  for (let i = 0; i < count; i++) {
    console.log(`[oracle ${id} ${i + 1}/${count}] ` + text.slice(i * chunkSize, (i + 1) * chunkSize) + '~');
    await new Promise(resolve => setTimeout(resolve, 8));
  }
}

export async function dumpSemanticTree(label) {
  const trees = [];
  for (const root of fiberRoots) {
    const tops = hostChildren(root.current, []);
    for (let i = 0; i < tops.length; i++) {
      trees.push(await describe(tops[i], String(i)));
    }
  }
  const snapshot = {label, platform: Platform.OS, trees, events: {log: eventLog.slice(), counts: Object.fromEntries(eventCounts)}, textLayout: textLines.slice()};
  await emit(snapshot);
  // Each snapshot covers what happened since the previous one.
  eventLog.length = 0;
  eventCounts.clear();
  textLines.length = 0;
  return snapshot;
}

// Every deep-linkable screen of the example list: a module page, plus a page per named example.
async function emitScreens() {
  const list = require('../upstream/js/utils/RNTesterList');
  const modules = Object.entries(list.Modules).map(([key, module]) => ({
    key,
    individual: module.showIndividualExamples === true,
    examples: module.examples.map(e => ({name: e.name ?? null, title: e.title, platform: e.platform ?? null, hidden: e.hidden === true})),
  }));
  await emit({label: 'screens', platform: Platform.OS, modules});
}

// <scheme>://probe/dump/<label> dumps the visible tree; rntester://example/<module>/<example> is RNTester's own.
export function installProbe() {
  const handle = url => {
    if (/^rntester(?:-legacy)?:\/\/probe\/screens/.test(url ?? '')) {
      emitScreens();
      return;
    }
    const match = /^rntester(?:-legacy)?:\/\/probe\/dump\/?(.*)$/.exec(url ?? '');
    if (match != null) {
      setTimeout(() => dumpSemanticTree(match[1] || 'dump'), 500);
    }
  };
  Linking.addEventListener('url', event => handle(event.url));
  Linking.getInitialURL().then(handle);
  globalThis.dumpSemanticTree = dumpSemanticTree;
}
