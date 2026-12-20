// Versioned docs. website/ is the docs of the unreleased Loom ("next"). Each release is an entry in versions.json
// (its values: the React Native minor, the React version it requires, the Expo SDK or null) and, only for a page whose
// text differs, a file in versioned/<version>/<same path>. A release's optional `without` lists the pages (paths under
// website/) that did not exist in it: they are left out of its site and its sidebar. A version's site is website/ with those files laid over it.
import fs from 'node:fs';
import path from 'node:path';

export const root = path.resolve(import.meta.dirname, '..');
export const CONTENT = ['docs', 'reference', 'architecture', 'benchmarks.md', 'index.md'];
export const EXPO_ONLY = ['reference/expo-plugin.md'];

export function loadVersions() {
  const data = JSON.parse(fs.readFileSync(path.join(root, 'versions.json'), 'utf8'));
  const order = Object.keys(data.versions);
  return {...data, order};
}

// Where a version's site lives under the site base: the latest at the root, `next` and the rest in a folder.
export function versionPath(data, version) {
  return version === data.latest ? '' : `${version}/`;
}

export function valuesOf(data, version) {
  return version === 'next' ? data.next : data.versions[version];
}

// Replaces @@token@@ with the version's value, and drops what an Expo-less version must not mention:
// <!--expo-->...<!--/expo--> spans, and the Expo tab of a PlatformTabs block.
export function transform(text, values) {
  let out = text;
  if (!values.expo) {
    out = out.replace(
      /<PlatformTabs :tabs="\[([^\]]*)\]">\n([\s\S]*?)<\/PlatformTabs>\n/g,
      (all, list, body) => {
        const tabs = [...list.matchAll(/'([^']*)'/g)].map(m => m[1]);
        const keep = tabs.findIndex(t => !/expo/i.test(t));
        const m = body.match(new RegExp(`<template #tab${keep}>\\n([\\s\\S]*?)</template>`));
        return m ? m[1].replace(/^\n+|\n+$/g, '') + '\n' : all;
      },
    );
    out = out.replace(/([ \t]*)<!--expo-->[\s\S]*?<!--\/expo-->([ \t]*\n)?/g, (all, lead, tail, offset, whole) => {
      const atLineStart = offset === 0 || whole[offset - 1] === '\n';
      return atLineStart ? '' : tail ? '\n' : '';
    });
  } else {
    out = out.replace(/<!--\/?expo-->/g, '');
  }
  return out.replace(/@@(\w+)@@/g, (all, name) => (name in values && values[name] !== null ? String(values[name]) : all));
}

export function dropExpoItems(sidebar) {
  const walk = items =>
    items
      .filter(i => !(i.link && i.link.startsWith('/reference/expo-plugin')))
      .map(i => (i.items ? {...i, items: walk(i.items)} : i));
  return Object.fromEntries(Object.entries(sidebar).map(([k, v]) => [k, walk(v)]));
}

// Drops the sidebar items that link to pages a version does not have (`without` in versions.json).
export function dropPages(sidebar, without = []) {
  const links = new Set(without.map(p => '/' + p.replace(/\.md$/, '')));
  const walk = items =>
    items.filter(i => !(i.link && links.has(i.link))).map(i => (i.items ? {...i, items: walk(i.items)} : i));
  return Object.fromEntries(Object.entries(sidebar).map(([k, v]) => [k, walk(v)]));
}

// Lays versioned/<version>/ over a copy of website/ in outDir and resolves the version's tokens in every page; the build reads outDir.
export function compose(data, version, outDir) {
  fs.rmSync(outDir, {recursive: true, force: true});
  fs.mkdirSync(outDir, {recursive: true});
  for (const entry of CONTENT) fs.cpSync(path.join(root, entry), path.join(outDir, entry), {recursive: true});
  const over = path.join(root, 'versioned', version);
  if (fs.existsSync(over)) fs.cpSync(over, outDir, {recursive: true});
  const values = valuesOf(data, version);
  for (const p of values.without ?? []) fs.rmSync(path.join(outDir, p), {force: true});
  if (!values.expo) for (const p of EXPO_ONLY) fs.rmSync(path.join(outDir, p), {force: true});
  const walk = dir => {
    for (const e of fs.readdirSync(dir, {withFileTypes: true})) {
      const f = path.join(dir, e.name);
      if (e.isDirectory()) walk(f);
      else if (f.endsWith('.md')) fs.writeFileSync(f, transform(fs.readFileSync(f, 'utf8'), values));
    }
  };
  walk(outDir);
}
