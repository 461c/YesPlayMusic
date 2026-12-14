'use strict';
const fs = require('node:fs');
const path = require('node:path');
const http = require('node:http');

const local = path.join(process.env.LOCALAPPDATA || process.cwd(), 'YesPlayMusicNext');
fs.mkdirSync(path.join(local, 'tmp'), { recursive: true });
process.env.TMP = process.env.TEMP = process.env.TMPDIR = path.join(local, 'tmp');
process.env.NODE_ENV = 'production';
process.env.ENABLE_GENERAL_UNBLOCK = 'false';

const apiPort = Number(process.env.YPM_API_PORT);
const webPort = Number(process.env.YPM_STATIC_PORT);
const readyFile = process.env.YPM_READY_FILE;
const log = path.join(local, 'api-startup.log');
function fail(err) {
  const detail = String(err.stack || err);
  try { fs.writeFileSync(log, detail); } catch {}
  console.error(detail);
  process.exit(1);
}
process.once('uncaughtException', fail);
fs.writeFileSync(log, 'Starting API');
const token = path.join(process.env.TMP, 'anonymous_token');
if (!fs.existsSync(token)) fs.writeFileSync(token, '', { flag: 'wx' });
const apiRoot = path.join(__dirname, 'node_modules', '@neteaseapireborn', 'api');
const api = require(path.join(apiRoot, 'server'));
const definitions = require('./ncmModDef');

const mime = {
  '.html': 'text/html; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.svg': 'image/svg+xml',
  '.png': 'image/png',
  '.jpg': 'image/jpeg',
  '.jpeg': 'image/jpeg',
  '.webp': 'image/webp',
  '.woff': 'font/woff',
  '.woff2': 'font/woff2',
  '.ttf': 'font/ttf',
  '.ico': 'image/x-icon',
};

function proxyApi(req, res, pathname) {
  const target = http.request({
    hostname: '127.0.0.1',
    port: apiPort,
    method: req.method,
    path: pathname.replace(/^\/api(?=\/|$)/, '') + new URL(req.url, 'http://127.0.0.1').search,
    headers: { ...req.headers, host: '127.0.0.1:' + apiPort },
  }, upstream => {
    res.writeHead(upstream.statusCode || 502, upstream.headers);
    upstream.pipe(res);
  });
  target.on('error', () => {
    if (!res.headersSent) res.writeHead(502);
    res.end();
  });
  req.pipe(target);
}

async function main() {
  const instance = await api.serveNcmApi({
    host: '127.0.0.1',
    port: apiPort,
    checkVersion: false,
    moduleDefs: definitions,
  });
  await new Promise((resolve, reject) => {
    if (instance.server.listening) return resolve();
    instance.server.once('listening', resolve);
    instance.server.once('error', reject);
  });

  const root = path.join(__dirname, 'renderer');
  const site = http.createServer((req, res) => {
    let url;
    try { url = new URL(req.url, 'http://127.0.0.1'); }
    catch (_) { res.writeHead(400).end(); return; }
    if (url.pathname === '/api' || url.pathname.startsWith('/api/')) {
      proxyApi(req, res, url.pathname);
      return;
    }
    if (!['GET', 'HEAD'].includes(req.method)) {
      res.writeHead(405).end();
      return;
    }
    let relative;
    try { relative = decodeURIComponent(url.pathname); }
    catch (_) { res.writeHead(400).end(); return; }
    const file = path.resolve(root, '.' + relative);
    if (file !== root && !file.startsWith(root + path.sep)) {
      res.writeHead(403).end();
      return;
    }
    fs.stat(file, (err, stat) => {
      const target = !err && stat.isFile() ? file : path.join(root, 'index.html');
      fs.readFile(target, (readErr, data) => {
        if (readErr) { res.writeHead(404).end(); return; }
        res.writeHead(200, {
          'Content-Type': mime[path.extname(target).toLowerCase()] || 'application/octet-stream',
          'Cache-Control': path.basename(target) === 'index.html' ? 'no-cache' : 'public, max-age=3600',
          'X-Content-Type-Options': 'nosniff',
        });
        res.end(req.method === 'HEAD' ? undefined : data);
      });
    });
  });

  site.listen(webPort, '127.0.0.1', () => {
    fs.writeFileSync(log, 'Ready');
    fs.writeFileSync(readyFile, 'ready');
  });
  site.on('error', fail);
}

main().catch(fail);
