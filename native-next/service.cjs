// Optional loopback companion. Uses the same API modules as the Android and
// Electron clients. No persistent login state is maintained in this process.
'use strict';
const path = require('node:path');
const fs = require('node:fs');
const os = require('node:os');
process.env.NODE_ENV = 'production';
process.env.ENABLE_GENERAL_UNBLOCK = 'false';
process.env.CORS_ALLOW_ORIGIN = 'http://127.0.0.1:10754';
const token = path.join(os.tmpdir(), 'anonymous_token');
if (!fs.existsSync(token)) fs.writeFileSync(token, '', { flag: 'wx' });
const root = path.join(__dirname, 'node_modules', '@neteaseapireborn', 'api');
const api = require(path.join(root, 'server'));
const routes = new Set(('/search /cloudsearch /song/detail /song/url /song/url/v1 /song/download/url /lyric ' +
 '/playlist/detail /playlist/track/all /login/qr/key /login/qr/create /login/qr/check /user/account ' +
 '/user/follows /user/followeds /mv/url /user/playlist /user/record /album /album/new /artists /artist/album /artist/mv /artist/sublist ' +
 '/artist/sub /album/sub /mv/sublist /album/sublist /top/playlist /recommend/songs /personal_fm ' +
 '/user/cloud /recommend/resource /top/song /simi/artist /playmode/intelligence/list /like ' +
 '/playlist/subscribe /playlist/create /playlist/delete /playlist/tracks /scrobble /fm_trash /daily_signin').split(' '));
async function run() {
 const defs = await api.getModulesDefinitions(path.join(root,'module'), {
  'daily_signin.js':'/daily_signin','fm_trash.js':'/fm_trash','personal_fm.js':'/personal_fm'
 });
 const moduleDefs = defs.filter(d => routes.has(d.route));
 if (!moduleDefs.some(d => d.route === '/login/qr/key')) throw Error('Missing login module');
 const app = await api.serveNcmApi({ host:'127.0.0.1',port:10754,checkVersion:false,moduleDefs });
 app.server.on('error', () => { console.error('Local port unavailable.'); process.exit(1); });
 console.log('Next API on 127.0.0.1:10754. Keep this window open while using the account.');
}
run().catch(() => { console.error('Next API failed. Check dependencies and port 10754.'); process.exitCode = 1; });
