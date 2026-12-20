// Adds a release to versions.json and copies nothing: node scripts/add-version.mjs <minor> --rnfull <x.y.z> --react <x.y> --reconciler <x.y.z> [--expo <sdk>] [--latest]
// A page the release lacks is listed in its versions.json `without` (paths under website/), which leaves it out of that release's site and sidebar.
// Without --expo the version has no Expo support, and its docs leave Expo out.
import fs from 'node:fs';
import path from 'node:path';
import {root} from '../.vitepress/versions.mjs';

const [minor, ...rest] = process.argv.slice(2);
const opt = name => {
  const i = rest.indexOf(`--${name}`);
  return i < 0 ? null : rest[i + 1];
};
if (!/^\d+\.\d+$/.test(minor ?? '') || !opt('rnfull') || !opt('react') || !opt('reconciler')) {
  console.error('usage: node scripts/add-version.mjs <minor> --rnfull <x.y.z> --react <x.y> --reconciler <x.y.z> [--expo <sdk>] [--latest]');
  process.exit(1);
}
const file = path.join(root, 'versions.json');
const data = JSON.parse(fs.readFileSync(file, 'utf8'));
const entry = {rn: minor, rnfull: opt('rnfull'), react: opt('react'), reconciler: opt('reconciler'), expo: opt('expo')};
const all = {...data.versions, [minor]: entry};
const key = v => v.split('.').map(Number);
data.versions = Object.fromEntries(
  Object.keys(all).sort((a, b) => key(b)[0] - key(a)[0] || key(b)[1] - key(a)[1]).map(v => [v, all[v]]),
);
if (rest.includes('--latest') || !data.latest) data.latest = minor;
fs.writeFileSync(file, JSON.stringify(data, null, 2) + '\n');
console.log(`${minor} added; latest ${data.latest}`);
