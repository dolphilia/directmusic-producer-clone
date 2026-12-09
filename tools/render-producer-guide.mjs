#!/usr/bin/env node

import { existsSync, mkdirSync, readFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { homedir } from 'node:os';
import { dirname, isAbsolute, join, relative, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const [output] = process.argv.slice(2);
if (!output || process.argv.length !== 3 || !output.endsWith('.pdf')) {
  throw new Error('Usage: node tools/render-producer-guide.mjs OUTPUT.pdf');
}

const repo = fileURLToPath(new URL('..', import.meta.url));
const manuscript = join(repo, 'docs/guides/producer/guidebook.md');
const markdown = readFileSync(manuscript, 'utf8');
const css = readFileSync(join(dirname(manuscript), 'print.css'), 'utf8');
const sourceRevision = markdown.match(/^対象はmacOS C\+\+版のソース `([a-f0-9]+)`/m)?.[1];
if (!sourceRevision) throw new Error('The manuscript must identify its source revision.');

const moduleDirs = [
  process.env.PRODUCER_GUIDE_NODE_MODULES,
  join(homedir(), '.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules'),
  join(repo, 'node_modules'),
].filter(Boolean);
const moduleDir = moduleDirs.find(directory =>
  existsSync(join(directory, 'marked/package.json')) && existsSync(join(directory, 'playwright/package.json')));
if (!moduleDir) throw new Error('Set PRODUCER_GUIDE_NODE_MODULES to a node_modules directory containing marked and playwright.');

const require = createRequire(join(resolve(moduleDir), 'package.json'));
const { marked } = require('marked');
const { chromium } = require('playwright');

const systemChrome = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome';
const executablePath = process.env.PRODUCER_GUIDE_CHROMIUM ??
  (existsSync(chromium.executablePath()) ? chromium.executablePath() : systemChrome);
if (!existsSync(executablePath)) throw new Error('Install Playwright Chromium or set PRODUCER_GUIDE_CHROMIUM.');

const browser = await chromium.launch({ executablePath, headless: true, args: ['--disable-gpu'] });
try {
  const page = await browser.newPage({ viewport: { width: 665, height: 956 } });
  await page.emulateMedia({ media: 'print' });
  await page.setContent(`<!doctype html>
<html lang="ja">
<head>
<meta charset="utf-8">
<title>DirectMusic Producer ガイドブック</title>
<style>${css}</style>
</head>
<body><main>${marked.parse(markdown)}</main></body>
</html>`);

  const links = await page.evaluate(() => {
    // Give the heading itself the visible destination used by the PDF link.
    for (const marker of document.querySelectorAll('main a[id]:empty')) {
      const block = marker.parentElement.matches('p') ? marker.parentElement : marker;
      const heading = block.nextElementSibling;
      if (!heading?.matches('h2, h3')) throw new Error(`Expected a heading after #${marker.id}.`);
      heading.id = marker.id;
      block.remove();
    }
    const tocHeading = [...document.querySelectorAll('h2')].find(heading => heading.textContent === '目次');
    const toc = document.createElement('nav');
    toc.setAttribute('aria-label', '目次');
    const tocList = tocHeading.nextElementSibling;
    if (!tocList?.matches('ul')) throw new Error('Expected a chapter list after the table of contents heading.');
    tocHeading.before(toc);
    toc.append(tocHeading, tocList);

    const links = [...document.querySelectorAll('a[href]')].map(link => link.getAttribute('href'));
    const missing = links.filter(href => href.startsWith('#') && !document.getElementById(href.slice(1)));
    if (missing.length) throw new Error(`Missing heading targets: ${missing.join(', ')}`);
    if (tocList.children.length !== document.querySelectorAll('h2[id]').length) {
      throw new Error('Every chapter must appear in the table of contents.');
    }
    return links.filter(href => !href.startsWith('#') && !URL.canParse(href));
  });

  const publishedLinks = Object.fromEntries(links.map(href => {
    const [file, fragment] = href.split('#', 2);
    const target = resolve(dirname(manuscript), file);
    const sourcePath = relative(repo, target);
    if (sourcePath.startsWith('..') || isAbsolute(sourcePath) || !existsSync(target)) {
      throw new Error(`Missing or out-of-repository reference: ${href}`);
    }
    const published = `https://github.com/dolphilia/directmusic-producer-clone/blob/${sourceRevision}/${sourcePath}`;
    return [href, fragment ? `${published}#${fragment}` : published];
  }));

  const layout = await page.evaluate(async publishedLinks => {
    for (const link of document.querySelectorAll('a[href]')) {
      const destination = publishedLinks[link.getAttribute('href')];
      if (destination) link.href = destination;
    }
    await document.fonts.ready;
    const overflows = [...document.querySelectorAll('main, pre, table, td, img')]
      .filter(element => element.scrollWidth > element.clientWidth + 1)
      .map(element => element.textContent.trim().slice(0, 70));
    return { chapters: document.querySelectorAll('h2[id]').length, overflows };
  }, publishedLinks);

  if (layout.overflows.length) {
    throw new Error(`Horizontal overflow: ${layout.overflows.join(', ')}`);
  }
  mkdirSync(dirname(resolve(output)), { recursive: true });
  const line = 'box-sizing:border-box;width:100%;padding:0 17mm;font:9.5px sans-serif;color:#526978;';
  await page.pdf({
    path: resolve(output),
    format: 'A4',
    preferCSSPageSize: true,
    printBackground: true,
    displayHeaderFooter: true,
    headerTemplate: `<div style="${line}text-align:right;">DIRECTMUSIC PRODUCER / macOS</div>`,
    footerTemplate: `<div style="${line}text-align:center;"><span class="pageNumber"></span> / <span class="totalPages"></span></div>`,
    margin: { top: '22mm', right: '17mm', bottom: '20mm', left: '17mm' },
    outline: true,
    tagged: true,
  });
  console.log(`${layout.chapters} chapter and appendix headings → ${resolve(output)}`);
} finally {
  await browser.close();
}
