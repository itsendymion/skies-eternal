#!/usr/bin/env node
// Render an exported .glb to a PNG, headless (three.js in Playwright's Chromium, software GL).
//
//   cd tools/models/render && npm install && npx playwright install chromium
//   node render.js <file.glb> <out.png> [query]
//
// query is index.html's (e.g. "yaw=200&pitch=15&zoom=0.6&hide=goscript,wall" or
// "anim=player.motion0.model0&t=0.5"). Prints what the file holds (records, animations)
// as JSON. Everything rendered comes from the user's disc: keep it under build/.
const http = require('http');
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright');

const [file, out, query] = process.argv.slice(2);
if (!file || !out) { console.error('usage: node render.js <file.glb> <out.png> [query]'); process.exit(2); }
const here = __dirname;
const glb = path.resolve(file);
const types = { '.html': 'text/html', '.js': 'text/javascript', '.glb': 'model/gltf-binary' };

const server = http.createServer((req, res) => {
  const url = decodeURIComponent(req.url.split('?')[0]);
  const target = url === '/model.glb' ? glb : path.join(here, path.normalize(url));
  if (target !== glb && !target.startsWith(here)) { res.writeHead(403); return res.end(); }
  fs.readFile(target, (err, data) => {
    if (err) { res.writeHead(404); return res.end(); }
    res.writeHead(200, { 'Content-Type': types[path.extname(target)] || 'application/octet-stream' });
    res.end(data);
  });
});

server.listen(0, '127.0.0.1', async () => {
  const port = server.address().port;
  const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
  try {
    const params = new URLSearchParams(query || '');
    const page = await browser.newPage({ viewport: { width: +(params.get('w') || 1024), height: +(params.get('h') || 768) } });
    page.on('console', m => { if (m.type() === 'error') console.error('console:', m.text()); });
    await page.goto(`http://127.0.0.1:${port}/index.html?f=/model.glb&${query || ''}`);
    await page.waitForFunction('window.DONE', null, { timeout: 300000 });
    console.log(JSON.stringify(await page.evaluate('window.INFO')));
    await (await page.$('canvas')).screenshot({ path: out });
  } finally {
    await browser.close();
    server.close();
  }
});
