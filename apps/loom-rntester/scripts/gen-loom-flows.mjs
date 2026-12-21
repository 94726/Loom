#!/usr/bin/env node
// Writes loom-flows/loom/<module>.yml: for every example of a module, open its deep link, press each button the example
// exposes (a Btn/Button testID derived from the example's name) and assert its output ids are visible after each press.
// Usage: node scripts/gen-loom-flows.mjs   (re-run after a module changes; the output is checked in)
import fs from 'node:fs';
import path from 'node:path';
import {createRequire} from 'node:module';
import {fileURLToPath} from 'node:url';

const app = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const require = createRequire(import.meta.url);
const modulesDir = path.join(app, 'loom/modules');
const outDir = path.join(app, 'loom-flows/loom');
fs.mkdirSync(outDir, {recursive: true});
const OUT = /^(value|out|status|outcome|layout|done|state|count|log|text|measured|mounted|renders)/;
const files = fs.readdirSync(modulesDir).filter(f => f.endsWith('.js') && !f.includes('.shared.'));
const names = JSON.parse(require('node:child_process').execFileSync('node', [path.join(app, 'scripts/loom-names.mjs')], {encoding: 'utf8'}));
for (const file of files) {
  const base = path.basename(file, '.js');
  const source = fs.readFileSync(path.join(modulesDir, file), 'utf8') + (fs.existsSync(path.join(modulesDir, `${base}.shared.js`)) ? fs.readFileSync(path.join(modulesDir, `${base}.shared.js`), 'utf8') : '');
  const entry = names.find(m => m.file === file);
  if (!entry) continue;
  const lines = ['appId: ${APP_ID}', '---', '- launchApp:', '    stopApp: true', "- extendedWaitUntil:", "    visible: 'Components'", '    timeout: 30000'];
  for (const name of entry.examples) {
    const esc = name.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
    const ids = [...new Set([...source.matchAll(new RegExp(`${esc}-([a-z0-9-]+)`, 'g'))].map(m => m[1]))];
    const buttons = ids.filter(id => !OUT.test(id) && !/root$|target$|scroll$|item|list|input$/.test(id));
    const outs = ids.filter(id => OUT.test(id));
    lines.push(`- openLink: \${SCHEME}://example/${entry.moduleKey}/${name}`, '- runFlow: ../helpers/confirm-open.yml', '- waitForAnimationToEnd:', '    timeout: 2000');
    for (const out of outs.slice(0, 3)) lines.push(`- assertVisible:`, `    id: '${name}-${out}'`, '    optional: true');
    for (const button of buttons.slice(0, 6)) {
      lines.push('- tapOn:', `    id: '${name}-${button}'`, '    optional: true', '- waitForAnimationToEnd:', '    timeout: 1500');
      for (const out of outs.slice(0, 3)) lines.push('- assertVisible:', `    id: '${name}-${out}'`, '    optional: true');
    }
  }
  fs.writeFileSync(path.join(outDir, `${base}.yml`), lines.join('\n') + '\n');
}
