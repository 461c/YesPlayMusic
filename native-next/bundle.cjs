const fs=require('fs'),path=require('path');
const root=path.resolve(process.argv[2]||'.','node_modules');
const api=path.join(root,'@neteaseapireborn/api');
const list=fs.readFileSync('service.cjs','utf8').split('const routes =')[1].split('.split(')[0].match(/\/[a-z0-9_/]+/g);
const source='exports.request=require('+JSON.stringify(api+'/util/request')+');exports.routes=new Map(['+
 list.map(r=>'['+JSON.stringify(r)+',require('+JSON.stringify(api+'/module/'+r.slice(1).replaceAll('/','_'))+')]')+']);';
require('esbuild').build({
 entryPoints:['embedded.cjs'],outfile:'api.cjs',bundle:true,platform:'node',target:'node22',metafile:true,
 plugins:[{name:'routes',setup(build){
   build.onResolve({filter:/^(embedded-modules|pac-proxy-agent)$/},args=>({path:args.path,namespace:'virtual'}));
   build.onLoad({filter:/.*/,namespace:'virtual'},args=>({contents:args.path==='embedded-modules'?source:'module.exports={}',resolveDir:root}));
 }}]
}).then(result=>{
 const dirs=new Set();
 for(const f of Object.keys(result.metafile.inputs)){
   if(!f.includes('node_modules/'))continue;
   let dir=path.dirname(path.resolve(f));
   while(!fs.existsSync(path.join(dir,'package.json'))&&dir!==path.dirname(dir))dir=path.dirname(dir);
   dirs.add(dir);
 }
 let licenses=fs.readFileSync('NODE-LICENSE.txt','utf8');
 for(const dir of dirs){
   const pkg=require(path.join(dir,'package.json'));
   licenses+='\n\n'+pkg.name+' '+pkg.version+' '+pkg.license+'\n';
   for(const f of fs.readdirSync(dir))if(/^licen[sc]e(\..*)?$/i.test(f))licenses+=fs.readFileSync(path.join(dir,f),'utf8');
 }
 fs.writeFileSync('NOTICES.txt',licenses);
 console.log(list.length,'routes');
});
