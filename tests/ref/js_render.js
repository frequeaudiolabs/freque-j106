const fs=require('fs'); const src=fs.readFileSync('/home/claude/j106_engine.js','utf8');
const makeHost=new Function(src+';return makeHost;')();
const [scn,outf,srArg]=process.argv.slice(2); const sr=+(srArg||44100);
let total=0, raw=new Array(18).fill(0), master=0.3, porta=0, limit=1, q=2; const ev=[];
for(const l of fs.readFileSync(scn,'utf8').split('\n')){ const a=l.trim().split(/\s+/);
  if(a[0]==='dur') total=Math.round(+a[1]*sr); else if(a[0]==='raw') raw=a.slice(1,19).map(Number); else if(a[0]==='on') ev.push({t:+a[1],k:1,n:+a[2]}); else if(a[0]==='off') ev.push({t:+a[1],k:0,n:+a[2]}); else if(a[0]==='master') master=+a[1]; else if(a[0]==='porta') porta=+a[1]; else if(a[0]==='limit') limit=+a[1]; else if(a[0]==='quality') q=+a[1]; }
const h=makeHost(sr,q); h.handle({t:'limit',v:limit}); h.handle({t:'master',v:master}); h.handle({t:'raw',raw}); if(porta>0) h.handle({t:'porta',v:porta});
ev.sort((x,y)=>x.t-y.t); const L=new Float32Array(total), R=new Float32Array(total); let pos=0, ei=0;
while(pos<total){ while(ei<ev.length&&ev[ei].t<=pos){ h.handle({t:ev[ei].k?'on':'off',n:ev[ei].n}); ei++; }
  let n=Math.min(128,total-pos); if(ei<ev.length) n=Math.min(n,Math.max(1,ev[ei].t-pos));
  h.process(L.subarray(pos,pos+n),R.subarray(pos,pos+n),n); pos+=n; }
fs.writeFileSync(outf,Buffer.concat([Buffer.from(L.buffer),Buffer.from(R.buffer)])); console.log('rendered',total);
