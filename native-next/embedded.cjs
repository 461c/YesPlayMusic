'use strict';
const fs = require('node:fs');
const http = require('node:http');
const secret = process.env.YPM_TOKEN;
delete process.env.YPM_TOKEN;
if (!/^[a-f0-9]{48}$/.test(secret)) throw Error('Start from the player');
process.env.ENABLE_GENERAL_UNBLOCK = 'false';
process.env.TMP = process.env.TEMP = process.env.TMPDIR = process.cwd();
fs.writeFileSync('anonymous_token','');
const {routes, request} = require('embedded-modules');
const server = http.createServer(async (req,res) => {
  const send = (status, body) => {
    res.writeHead(status, {'Content-Type':'application/json','Cache-Control':'no-store'});
    res.end(JSON.stringify(body));
  };
  if (req.headers['x-ypm-session'] !== secret || !['GET','POST'].includes(req.method))
    return send(403,{});
  try {
    const url = new URL(req.url,'http://127.0.0.1');
    if (!routes.has(url.pathname)) return send(404,{});
    const query = Object.create(null);
    for (const [k,v] of url.searchParams)
      if (!['proxy','domain','cookie','crypto','ua','e_r','checkToken'].includes(k)) query[k]=v;
    query.cookie = Object.fromEntries((req.headers.cookie||'').split(/;\s*/).filter(s=>s.includes('='))
      .map(s=>[s.slice(0,s.indexOf('=')),s.slice(s.indexOf('=')+1)]));
    const result = await routes.get(url.pathname)(query,request);
    send(200,result.body);
  } catch (e) { send(502,{code:502}); }
});
server.listen(0,'127.0.0.1',()=>{
  fs.writeFileSync('ready-'+secret.slice(0,12),String(server.address().port));
});
