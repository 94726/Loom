import path from 'node:path';
import {defineConfig} from 'vitepress';
import {sourceLinks} from './sourceLinks.mts';
import {sidebar as nextSidebar} from './sidebar.mjs';
import {dropExpoItems, dropPages, loadVersions, root, transform, valuesOf, versionPath} from './versions.mjs';

// Served from https://streetwriters.github.io/<repository>/ on GitHub Pages (docs.yml sets the base from the repository name); `/` for local dev and preview.
const siteBase = process.env.LOOM_DOCS_BASE ?? '/';

// website/ is the unreleased docs ("next"). scripts/build-versions.mjs builds every release: it composes the version's
// source (website/ plus versioned/<version>/) in LOOM_DOCS_SRC and builds it under LOOM_DOCS_PATH. Without them this is
// the plain `next` site at the base.
const data = loadVersions();
const version = process.env.LOOM_DOCS_VERSION ?? 'next';
const values = valuesOf(data, version);
const base = siteBase + (process.env.LOOM_DOCS_PATH ?? '');
const switcher = process.env.LOOM_DOCS_VERSION
  ? {
      current: version,
      versions: ['next', ...data.order].map(v => {
        const at = v === 'next' ? 'next/' : versionPath(data, v);
        return {name: v, label: v === 'next' ? 'next (unreleased)' : v === data.latest ? `${v} (latest)` : v, base: siteBase + at};
      }),
    }
  : null;
const home = values.expo
  ? {install: 'npx expo install react-native-loom', alt: 'Or <code>npx loom setup</code> in a bare app.', run: 'npx expo run:android'}
  : {install: 'npm install react-native-loom', alt: 'Then <code>npx loom setup</code>.', run: 'npx react-native run-android'};
const sidebar = dropPages(values.expo ? nextSidebar : dropExpoItems(nextSidebar), values.without);

export default defineConfig({
  base,
  srcDir: process.env.LOOM_DOCS_SRC ?? '.',
  srcExclude: ['versioned/**'],
  outDir: process.env.LOOM_DOCS_OUT ?? '.vitepress/dist',
  // Snapshots share the site's public files (the logo, favicon and images).
  vite: {
    publicDir: path.join(root, 'public'),
    define: {__LOOM_HOME__: JSON.stringify(home)},
    plugins: [{name: 'loom-version-tokens', enforce: 'pre', transform: (code: string, id: string) => (id.endsWith('.md') ? transform(code, values) : null)}],
  },
  title: 'Loom',
  description: 'A faster renderer for React Native: instant updates, unchanged libraries, and JavaScript on the thread you choose.',
  cleanUrls: true,
  markdown: {config: md => sourceLinks(md)},
  lastUpdated: true,
  head: [
    ['link', {rel: 'preconnect', href: 'https://fonts.googleapis.com'}],
    ['link', {rel: 'preconnect', href: 'https://fonts.gstatic.com', crossorigin: ''}],
    ['link', {rel: 'stylesheet', href: 'https://fonts.googleapis.com/css2?family=Geist:wght@400..900&family=Geist+Mono:wght@400..700&display=swap'}],
    ['link', {rel: 'icon', type: 'image/png', href: `${base}favicon.png`}],
    ['meta', {property: 'og:image', content: `${base}social-preview.png`}],
    ['meta', {name: 'theme-color', content: '#61DAFB'}],
  ],
  themeConfig: {
    logo: '/logo.svg',
    siteTitle: 'Loom',
    nav: [
      {text: 'Docs', link: '/docs/start/what-is-loom'},
      {text: 'API Reference', link: '/reference/settings'},
      {text: 'Architecture', link: '/architecture/overview'},
      {text: 'Benchmarks', link: '/benchmarks'},
    ],
    socialLinks: [{icon: 'github', link: 'https://github.com/streetwriters/Loom'}],
    sidebar,
    loomVersions: switcher,
    search: {provider: 'local'},
    footer: {
      message: 'Released under the MIT License.',
      copyright: 'Loom is not affiliated with Meta. React Native is a trademark of Meta Platforms, Inc.',
    },
  },
});