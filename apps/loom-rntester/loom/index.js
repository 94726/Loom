// The Loom tab's modules, one per feature area. Registered into the RNTester list by scripts/sync-rntester.mjs, which
// points upstream's RNTesterListFbInternal at this file.
import renderer from './modules/renderer';

const modules = [renderer];

export const Components = modules.map(module => ({key: module.moduleKey, module}));
export const APIs = [];
