const {spawn}=require('node:child_process'),fs=require('fs'),assert=require('assert/strict');
const dir=fs.mkdtempSync(process.cwd()+'/ypm-');
const token='a'.repeat(48);
const child=spawn(process.execPath,[require.resolve('./api.cjs')],{cwd:dir,env:{...process.env,YPM_TOKEN:token},stdio:'inherit'});
(async()=>{
 const ready=dir+'/ready-'+token.slice(0,12);
 for(let i=0;i<100&&!fs.existsSync(ready)&&child.exitCode===null;i++)await new Promise(r=>setTimeout(r,50));
 const base='http://127.0.0.1:'+fs.readFileSync(ready,'utf8');
 const headers={'X-YPM-Session':token};
 assert.equal((await fetch(base)).status,403);
 assert.equal((await fetch(base+'/unknown',{headers})).status,404);
 const result=await fetch(base+'/login/qr/create?key=test&qrimg=true',{headers});
 assert.match((await result.json()).data.qrimg,/^data:image\/png;base64,/);
 console.log('private API and QR OK');
})().finally(()=>{child.kill();fs.rmSync(dir,{recursive:true,force:true})});
