/** `LayoutAnimation.configureNext` for the Loom renderer: native animates the next commit's created, moved and removed views. */
'use strict';

/** The transitions' C++ TurboModule (LoomTransitionsLibrary.cpp), or null without it. */
let transitionsModule;
function nativeModule() {
  if (transitionsModule === undefined) {
    transitionsModule = require('../../TurboModule/TurboModuleRegistry').get('LoomTransitions');
  }
  return transitionsModule;
}

/** Returns whether native took the animation; `onEnd` runs when everything it started has ended. */
function configureNext(config, onEnd) {
  const module = nativeModule();
  return module != null && module.configureNextLayoutAnimation(config, onEnd ?? null) === true;
}

module.exports = {configureNext};
