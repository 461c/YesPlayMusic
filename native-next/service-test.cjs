// Offline contract test against the API server adapter used by this repository.
const fs = require('node:fs');
const vm = require('node:vm');
const assert = require('node:assert/strict');
const path = require('node:path');
const routes = ['/login/qr/key', '/login/qr/check', '/login/qr/create', '/user/account', '/playlist/tracks', '/song/download/url', '/mv/url', '/login/cellphone', '/user/cloud/del'];
let params;
const server = {
 async getModulesDefinitions() { return routes.map(route => ({route})); },
 async serveNcmApi(opts) { params = opts; return {server:{on(){}}}; }
};
const context = {
 __dirname, process:{env:{}},console:{log(){},error(){}},
 require(id){if(id==='node:fs')return {existsSync:()=>true};
  if(id.startsWith('node:'))return require(id);
  assert.equal(path.basename(id),'server');return server;
 }
};
vm.runInNewContext(fs.readFileSync('service.cjs','utf8'), context);
setImmediate(()=>{
 assert.equal(params.host,'127.0.0.1');
 assert.equal(params.port,10754);
 assert.deepEqual(Array.from(params.moduleDefs,x=>x.route),routes.slice(0,-2));
 console.log('OK: loopback-only configuration, API module selection.');
});
