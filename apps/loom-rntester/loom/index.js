// The Loom tab's modules, one per feature area. Registered into the RNTester list by scripts/sync-rntester.mjs, which
// points upstream's RNTesterListFbInternal at this file.
import renderer from './modules/renderer';
import folding from './modules/folding';
import state from './modules/state';
import lists from './modules/lists';
import motion from './modules/motion';
import paint from './modules/paint';
import layout from './modules/layout';
import startup from './modules/startup';
import settings from './modules/settings';
import libraries from './modules/libraries';
import tools from './modules/tools';
import regressions from './modules/regressions';

const modules = [renderer, folding, state, lists, motion, paint, layout, startup, settings, libraries, tools, regressions];

export const Components = modules.filter(module => module.examples.length > 0).map(module => ({key: module.moduleKey, module}));
export const APIs = [];
