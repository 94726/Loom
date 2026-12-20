#!/usr/bin/env node
// Opens every RNTester example through its deep link on one flavor, dumps the native view tree of each and checks the
// app stays alive. Usage: node scripts/run-examples.mjs android <stock|loom> <out dir> [serial]
// Then: node scripts/oracle-diff.mjs record|diff android <out dir>/<flavor>.log
import fs from 'node:fs';
import path from 'node:path';
import {execFileSync, spawn} from 'node:child_process';
import {fileURLToPath} from 'node:url';

const app = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const [platform, flavor, outDir, serial = 'emulator-5554'] = process.argv.slice(2);
if (platform !== 'android' || !['stock', 'loom'].includes(flavor) || !outDir) {
  console.error('usage: run-examples.mjs android <stock|loom> <out dir> [serial]');
  process.exit(2);
}
const excluded = JSON.parse(fs.readFileSync(path.join(app, 'excluded-examples.json'), 'utf8'));
const list = fs.readFileSync(path.join(app, 'upstream/js/utils/RNTesterList.android.js'), 'utf8');
const examples = [];
for (const match of list.matchAll(/key:\s*'([^']+)'[^}]*?require\('\.\.\/examples\/([^/']+)\//gs)) {
  if (!(match[2] in excluded)) examples.push(match[1]);
}
const pkg = `com.loom.rntester.${flavor}`;
const scheme = flavor === 'stock' ? 'rntester-legacy' : 'rntester';
const adb = (...args) => execFileSync('adb', ['-s', serial, ...args], {encoding: 'utf8', stdio: ['ignore', 'pipe', 'pipe']});
const sleep = ms => new Promise(resolve => setTimeout(resolve, ms));
const open = url => adb('shell', 'am', 'start', '-a', 'android.intent.action.VIEW', '-d', "'" + encodeURI(url) + "'", pkg);

fs.mkdirSync(outDir, {recursive: true});
const logFile = path.join(outDir, `${flavor}.log`);
adb('logcat', '-c');
const logger = spawn('adb', ['-s', serial, 'logcat'], {stdio: ['ignore', fs.openSync(logFile, 'w'), 'ignore']});
adb('shell', 'am', 'force-stop', pkg);
adb('shell', 'monkey', '-p', pkg, '-c', 'android.intent.category.LAUNCHER', '1');
await sleep(9000);

const results = {};
for (const key of examples) {
  const alive = () => adb('shell', 'pidof', pkg).trim() !== '';
  try {
    open(`${scheme}://example/${key}`);
    await sleep(3500);
    open(`${scheme}://probe/dump/ex-${key}`);
    await sleep(3500);
    results[key] = alive() ? 'ok' : 'crashed';
  } catch (error) {
    results[key] = `error: ${String(error.message).split('\n')[0]}`;
  }
  if (results[key] !== 'ok') {
    adb('shell', 'monkey', '-p', pkg, '-c', 'android.intent.category.LAUNCHER', '1');
    await sleep(9000);
  }
}
await sleep(1500);
logger.kill();
fs.writeFileSync(path.join(outDir, `${flavor}-results.json`), JSON.stringify(results, null, 1));
const bad = Object.entries(results).filter(([, status]) => status !== 'ok');
console.log(`${flavor}: ${examples.length - bad.length}/${examples.length} examples ran`);
for (const [key, status] of bad) console.log(`  ${key}: ${status}`);
