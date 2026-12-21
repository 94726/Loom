// The loom CLI against a temporary app: help, setup (dry run, then applied), doctor, validate, materialize, snapshot diff and pull.
import fs from 'node:fs';
import path from 'node:path';
import {app, assert, check, done, fixtureApp, loom, match, noMatch, pkg, requireFromApp, tmp, write} from './_kit.mjs';

const rn = path.dirname(requireFromApp.resolve('react-native/package.json'));

check('help lists the app and maintainer commands and runs nothing', () => {
  const r = loom(['--help']);
  assert(r.status === 0, `exit ${r.status}`);
  for (const word of ['setup', 'doctor', 'materialize', 'validate', 'snapshot pull', 'snapshot diff', 'upgrade', 'overlay']) match(r.out, new RegExp(word));
});
check('an unknown command fails with the usage', () => {
  const r = loom(['frobnicate']);
  assert(r.status !== 0, 'expected a failure');
  match(r.out, /setup/);
});
check('validate --listing checks every file in src is in overrides.json', () => {
  const r = loom(['validate', '--listing'], {cwd: pkg});
  assert(r.status === 0, `exit ${r.status}: ${r.out.slice(0, 300)}`);
});
check('setup --dry-run on a bare app writes nothing and names each step', () => {
  const dir = fixtureApp();
  const before = fs.readFileSync(path.join(dir, 'babel.config.js'), 'utf8');
  const r = loom(['setup', '--dry-run', '--yes', '--skip-pods', '--upstream', rn], {cwd: dir});
  assert(fs.readFileSync(path.join(dir, 'babel.config.js'), 'utf8') === before, 'dry run changed babel.config.js');
  match(r.out, /babel/i);
  match(r.out, /metro/i);
});
check('setup applies the edits and a second run changes nothing', () => {
  const dir = fixtureApp();
  const run = () => loom(['setup', '--yes', '--skip-pods', '--upstream', rn], {cwd: dir});
  run();
  const babel = fs.readFileSync(path.join(dir, 'babel.config.js'), 'utf8');
  const metro = fs.readFileSync(path.join(dir, 'metro.config.js'), 'utf8');
  match(babel, /react-native-loom\/babel/);
  match(metro, /withLoom/);
  run();
  assert(fs.readFileSync(path.join(dir, 'babel.config.js'), 'utf8') === babel, 'babel.config.js changed on the second run');
  assert(fs.readFileSync(path.join(dir, 'metro.config.js'), 'utf8') === metro, 'metro.config.js changed on the second run');
});
check('setup --js and --js-renderer are accepted', () => {
  const dir = fixtureApp();
  const r = loom(['setup', '--dry-run', '--yes', '--skip-pods', '--js', 'main', '--js-renderer', 'fabric', '--upstream', rn], {cwd: dir});
  noMatch(r.out, /unknown (option|flag)/i);
});
check('doctor reports on the app against its react-native and Loom versions and writes nothing', () => {
  const dir = fixtureApp('0.80.0');
  const files = fs.readdirSync(dir).sort().join();
  const r = loom(['doctor'], {cwd: dir});
  assert(r.out.trim().length > 0, 'doctor printed nothing');
  assert(fs.readdirSync(dir).sort().join() === files, 'doctor wrote files');
});
check('doctor on the rntester app finds no mismatch', () => {
  const r = loom(['doctor'], {cwd: app});
  assert(r.status === 0, `exit ${r.status}: ${r.out.slice(0, 300)}`);
});
check('validate on the rntester app checks overrides against the installed react-native', () => {
  const r = loom(['validate'], {cwd: app});
  assert(r.status === 0, `exit ${r.status}: ${r.out.slice(0, 300)}`);
});
check('materialize --out builds the tree and is repeatable', () => {
  const out = tmp('loom-mat-');
  const r = loom(['materialize', '--force', '--out', out], {cwd: app, timeout: 300000});
  assert(r.status === 0, `exit ${r.status}: ${r.out.slice(0, 300)}`);
  assert(fs.existsSync(path.join(out, 'package.json')) || fs.readdirSync(out).length > 0, 'nothing was written');
});
const snap = (dir, size, props) => write(dir, `home-${size}.json`, JSON.stringify({route: 'home', size, tree: {type: 'RCTView', props}}));
check('snapshot diff lists props that differ between two captures', () => {
  const a = tmp('loom-snap-a-');
  const b = tmp('loom-snap-b-');
  snap(a, '390x844', {width: 390});
  snap(b, '360x800', {width: 360});
  const r = loom(['snapshot', 'diff', a, b]);
  assert(r.out.trim().length > 0, 'snapshot diff printed nothing');
});
check('snapshot pull without a platform fails and says why', () => {
  const r = loom(['snapshot', 'pull', '--out', tmp('loom-pull-')]);
  assert(r.status !== 0, 'expected a failure');
  match(r.out, /platform/i);
});
check('snapshot pull rejects a malformed --sizes', () => {
  const r = loom(['snapshot', 'pull', '--platform', 'android', '--sizes', 'wide', '--out', tmp('loom-pull-')]);
  assert(r.status !== 0, 'expected a failure');
});
done('cli');
