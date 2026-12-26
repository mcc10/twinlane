import glob,json,re,zipfile,sys,os
from scsyndef import parse, quicken
log={}
for l in open('/home/claude/lib/probe.log',errors='replace'):
    if l.startswith('DEF|'): _,bank,f,name,gate,credit,_c=l.rstrip('\n').split('|',6); log[name]=(bank,credit)
meas=json.load(open('/home/claude/lib/measure.json')) if os.path.exists('/home/claude/lib/measure.json') else {}
HIDE=re.compile(r'_slide|^(gate|out|out_bus|freq|note|amp|pan|accelerate|speed|n|begin|end|seed|rand_buf|env_curve|trig|vel|norm|mod_phase_offset|phase_offset|nyquist|attack_level|decay_level|use_compressor|cutoff_env_curve|disable_wave|pSwitch|filterswitch|max_delay_time|sustain_level|note_resolution)$')
SONIC={'blade':'pads','dark_ambience':'pads','hollow':'pads','growl':'pads','supersaw':'leads','prophet':'leads','tb303':'bass','bass_foundation':'bass','bass_highend':'bass','subpulse':'bass','chipbass':'chip','chiplead':'chip','chipnoise':'chip','kalimba':'percussion','organ_tonewheel':'organ','rhodey':'keyboards','rodeo':'keyboards','pluck':'guitar','gabberkick':'drums','winwood_lead':'leads','hoover':'leads','zawa':'leads','tech_saws':'leads'}
DIRT={'super808':'drums','superkick':'drums','superhat':'drums','supersnare':'drums','superclap':'drums','soskick':'drums','soshats':'drums','sostoms':'drums','sossnare':'drums','supergong':'bells','superpiano':'keyboards','supermandolin':'guitar','superhammond':'organ','supervibe':'percussion','superfork':'bells','superreese':'bass','supersiren':'misc','supernoise':'misc','superstatic':'misc','supergrind':'misc'}
ORDER=['leads','bass','pads','keyboards','organ','bells','strings','winds','guitar','percussion','drums','chip','waves','misc']
def nice(n): n=re.sub(r'([a-z0-9])([A-Z])',r'\1 \2',n).replace('_',' ').replace('-',' '); return n[:1].upper()+n[1:]
WORDS={'att':'Attack','dec':'Decay','sus':'Sustain','rel':'Release','rq':'Resonance (less is more)','res':'Resonance','crv':'Curve'}
def spec(n,d,src,name):
    l=n.lower()
    if src=='Sonic Pi':
        if n in('cutoff','cutoff_min') or n in('slope_start','slope_intermediate'): return 20,130,'lin','note'
        if n=='res': return 0,.99,'lin',''
        if n in('sub_detune','detune1','detune2'): return -24,24,'lin','st'
        if n=='detune': return 0,2,'lin','st'
        if n=='mod_range': return 0,24,'lin','st'
        if n in('wave','mod_wave'): return 0,3 if n=='wave' else 3,'steps',''
        if n in('mod_invert_wave','invert_wave','use_chorus'): return 0,1,'steps',''
        if n=='mod_phase': return .01,4,'exp','s'
        if n=='sustain': return 0.001,8,'exp','s'
    if n in('sustain','dur') : return .02,12,'exp','s'
    if n=='voice': return 0,3,'lin',''
    if re.search(r'(curve|crv)$',l): return -20,20,'lin',''
    if re.search(r'(sus|level|amp|mix|blend|width|depth|pos|damp|coef|center|stereo|peak)$',l) and 0<=d<=1: return 0,1,'lin',''
    if re.search(r'(att|attack|dec|decay|rel|release|time|glide|lag|hold|delay|del|ring|rs_onset|rs_delay|vdelay|vonset|delayt|clicksus|impulsesus)$',l) and d<=30:
        hi=max(8,4*d) if d>.02 or not re.search('att|glide|lag|click',l) else 4
        return .001,hi,'exp','s'
    if (re.search(r'(freq\d?|cutoff|hz\d?|filter(lo|hi|min|max|freq)|pass|hpf|lpf|start|end|rate|bottom|top|peak|lo|hi|driver(max|min))$',l) and d>=40): return 20,20000,'exp','Hz'
    if re.search(r'rq$',l): return .05,1.5,'exp',''
    if re.search(r'(rate|speed|lfo|lfofreq|vrate|beatfreq|pulsefreq)$',l): return .02,max(30,2*d),'exp','Hz'
    if n in('blockflute','larigot','tierce','nazard','sifflute','blockFlute','bass','quint','fundamental','oct'): return 0,8,'lin',''
    if d==0: return 0,1,'lin',''
    if d<0: return 4*d,-4*d,'lin',''
    if d>=50: return d/10,d*10,'exp',''
    if d<=1 and not re.search('ratio|harmonic|gain|index',l): return 0,1,'lin',''
    return 0,round(4*d,3),'lin',''
known=set(open('/home/claude/lib/ug.txt').read().split())|{'MulAdd','Sum3','Sum4','K2A','DC'}
idx=[]; files=[]
for f in sorted(glob.glob('/home/claude/lib/out/*.scsyndef')):
    b=quicken(open(f,'rb').read()); ver,name,ctl,ug=parse(b)
    if set(ug)-known or any(c[0]=='rand_buf' for c in ctl) : print('skip',name,set(ug)-known); continue
    if name in('trig_demo','sonic-pi-piano_gated','debug'): continue
    if name.startswith('sonic-pi-'): src='Sonic Pi'; key=name[9:-6]; bank=SONIC.get(key,'waves'); credit='Sam Aaron and Sonic Pi contributors'; label=nice(key)
    elif log[name][0]=='dirt': src='SuperDirt'; bank=DIRT.get(name,'leads'); credit='Alex McLean, Julian Rohrhuber and SuperDirt contributors'; label=nice(name)
    else: src='SCLOrkSynths'; bank,credit=log[name]; credit='' if credit in('nil','') else credit; label=nice(name)
    e=dict(name=name,label=label,bank=bank,credit=credit,source=src); role={'freq':'freq','note':'note','amp':'amp','pan':'pan','out':'out','out_bus':'out','gate':'gate'}
    raw=open(f,'rb').read(); off=0; ps=[]; at={}
    # control indices again, from the parser's order
    pos=0
    for n,d,k in ctl:
        at[n]=pos; pos+=k
        if n in role: e[role[n]]=at[n]; continue
        if HIDE.search(n) or k>1: continue
        lo,hi,c,u=spec(n,d,src,name); 
        if c=='exp': d=max(lo,d) 
        hi=max(hi,d); lo=min(lo,d) if c!='exp' else lo
        ps.append(dict(name=n,label=WORDS.get(n,nice(n)),lo=lo,hi=hi,**{'def':round(d,6)},curve=c,unit=u,i=at[n]))
    pri=lambda p:0
    e['params']=ps[:44]
    m=meas.get(name); e['gain']=1.0
    if m:
        if m['drop']: print('drop',name,m); continue
        e['gain']=m['gain']
    if 'amp' not in e: print('no amp',name); continue
    idx.append(e); files.append((name,b))
idx.sort(key=lambda e:(ORDER.index(e['bank']),e['label'].lower()))
z=zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_DEFLATED,compresslevel=9)
def put(n,d): i=zipfile.ZipInfo(n,(2026,12,26,0,0,0)); i.compress_type=zipfile.ZIP_DEFLATED; z.writestr(i,d)
put('index.json',json.dumps(idx,separators=(',',':')))
for n,b in files: put(n+'.scsyndef',b)
z.close(); print(len(idx),os.path.getsize(sys.argv[1]),max(len(e['params']) for e in idx)); import collections; print(collections.Counter(e['bank'] for e in idx))
