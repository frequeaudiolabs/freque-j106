import json,subprocess,numpy as np,sys
fac=json.load(open('/home/claude/j106_factory.json'))
def run(name,raw,events,dur,extra=''):
    L=[f"dur {dur}","raw "+' '.join(map(str,raw)),"master 0.3","limit 0"]+extra.split(';')+events
    open('b.txt','w').write('\n'.join(x for x in L if x)+'\n')
    subprocess.run(['node','js_render.js','b.txt','b_js.f32'],capture_output=True,check=True); subprocess.run(['./eng_render','b.txt','b_c.f32'],capture_output=True,check=True)
    n=int(dur*44100); a=np.fromfile('b_c.f32',dtype=np.float32)[:n].astype(float); b=np.fromfile('b_js.f32',dtype=np.float32)[:n].astype(float)
    cr=np.corrcoef(a,b)[0,1] if a.std()>1e-9 and b.std()>1e-9 else (1.0 if a.std()<1e-9 and b.std()<1e-9 else 0.0)
    return cr,np.sqrt((a**2).mean())/(np.sqrt((b**2).mean())+1e-12),abs(a).max(),abs(b).max()
ev=["on 0 55","on 0 62","on 0 67","on 2048 74","off 26000 55","off 26000 62","off 26000 67","off 26000 74"]
worst=(2,None); res=[]
sel=range(128) if len(sys.argv)<2 else [int(x) for x in sys.argv[1:]]
for i in sel:
    cr,rr,pa,pb=run(fac[i]['name'],fac[i]['raw'],ev,1.5); res.append((cr,rr,i,fac[i]['name'],pa,pb))
res.sort()
print('最も合わない5つ:'); 
for r in res[:5]: print('  #%d %-18s corr %.5f rms比 %.4f peak c %.3f js %.3f'%(r[2],r[3],r[0],r[1],r[4],r[5]))
print('128音の corr: 最小 %.5f / 平均 %.5f ; rms比の範囲 %.4f〜%.4f'%(min(r[0] for r in res),np.mean([r[0] for r in res]),min(r[1] for r in res),max(r[1] for r in res)))
