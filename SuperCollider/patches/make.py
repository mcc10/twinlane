"""Builds scpatches.zip: every synth of the library and Twinlane's own patches, as text and compiled. Needs sclang.
   python3 make.py WORKFOLDER   writes the texts, runs compile.scd, and packs what compiled."""
import sys,os,re,json,zipfile,subprocess,shutil
H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H); from own import P; import decompile
L=H+'/../library/'; z=zipfile.ZipFile(L+'library.zip'); J=json.loads(z.read('index.json')); W=sys.argv[1]; shutil.rmtree(W,ignore_errors=True); os.makedirs(W)
def skip(t,i):
    if t[i:i+2]=='//': j=t.find('\n',i); return len(t) if j<0 else j
    if t[i:i+2]=='/*': j=t.find('*/',i+2); return len(t) if j<0 else j+2
    if t[i] in '"\'':
        q=t[i]; i+=1
        while i<len(t) and t[i]!=q: i+=2 if t[i]=='\\' else 1
        return i+1
    if t[i]=='$': return i+(3 if t[i+1:i+2]=='\\' else 2)
    return i
def defs(t):
    i=0
    while i<len(t):
        j=skip(t,i)
        if j!=i: i=j; continue
        m=re.compile(r'SynthDef(?:\.new)?\s*\(\s*(\\\w+|"[^"]*"|\'[^\']*\')').match(t,i)
        if m and (i==0 or not (t[i-1].isalnum() or t[i-1]=='_')):
            q=t.index('(',i)+1; d=1
            while d:
                k=skip(t,q)
                if k!=q: q=k; continue
                d+=(t[q] in '([{')-(t[q] in ')]}'); q+=1
            yield m.group(1).strip('\\"\''),t[i:q]; i=q; continue
        i+=1
SRC={}
for r,_,fs in os.walk(L+'sources'):
    for f in fs:
        if f.endswith('.scd'):
            t=open(r+'/'+f,errors='replace').read().replace('\r','')
            m=re.match(r'\s*(/\*.*?\*/|(?://[^\n]*\n)+)',t,re.S); head=m.group(1).strip() if m and len(m.group(1))<1500 and 'SCLOrk' in r else ''
            for n,c in defs(t): SRC.setdefault(n,(c,head))
def num(x): s='%.6g'%x; return s
def startat(c,n,v): # another start for an argument, or an argument more
    m=re.search(r'(?<![\w.])'+re.escape(n)+r'\s*=\s*(-?[\d.]+(?:e-?\d+)?)(?=\s*[,|;)\n])',c)
    if m: return c[:m.start(1)]+num(v)+c[m.end(1):]
    return c
def dirt(c,amp):
    c=re.sub(r'DirtFreqScale\.kr\(speed,\s*accelerate,\s*([^()]+)\)',r'(speed * (1 + Line.kr(0, accelerate, \1)))',c); c=c.replace('DirtFreqScale.kr(speed, accelerate)','speed')
    c=c.replace('~dirt.numChannels, ','').replace('~dirt.numChannels','2'); 
    if 'DirtPan.ar' in c:
        c=c.replace('DirtPan.ar(','place.('); help_='var place = { |s, pan = 0, env = 1| s = s.asArray; if(s.size < 2) { Pan2.ar(s[0], pan, env * amp) } { Balance2.ar(s[0], s[1], pan, env * amp) } };'
        m=re.search(r'\{\s*\|([^|]*)\|',c)
        if m: c=c[:m.start(1)]+m.group(1)+', amp = '+num(amp)+'|\n\t\t'+help_+c[m.end():]
        else: m=re.search(r'\barg\b([^;]*);',c); c=c[:m.end(1)]+', amp = '+num(amp)+';\n\t'+help_+c[m.end():]
    return c
names=set(); made=[]
def put(kind,group,name,about,ranges,code):
    n=name; k=2
    while n in names: n='%s %d'%(name,k); k+=1
    names.add(n); t='// tl-info %s %s - %s\n%s\n\n%s\n'%(kind,group,about,'\n'.join('// '+r for r in ranges),code); open(W+'/'+n+'.scd','w').write(t); made.append(n)
for k,g,n,a,r,c in P: put(k,g,n,a,r.split('\n'),c)
NICE={'leads':'Leads','bass':'Bass','pads':'Pads','keyboards':'Keyboards','organ':'Organ','bells':'Bells','strings':'Strings','winds':'Winds','guitar':'Guitar','percussion':'Percussion','drums':'Drums','chip':'Chip','waves':'Waves','misc':'More'}
for x in J:
    n=x['name']; amp=x.get('gain',1)*.63; st={p['name']:p['def'] for p in x['params']}; st['amp']=amp; how=''
    if n in SRC and 'varlag.(' not in SRC[n][0]:
        c,head=SRC[n]
        if x['source']=='SuperDirt': c=dirt(c,amp)
        else:
            for a,v in st.items(): c=startat(c,a,v)
            c=re.sub(r'(Normalizer\.ar\([^;]*?),\s*0\.01\)',r'\1, 0.001)',c)
        if head: c=head+'\n\n'+c
    else: _,_,c=decompile.code(z.read(n+'.scsyndef'),start=st); how=' (written in Overtone; this is the same synth in SuperCollider)'
    r=['%s %s %s %s%s'%(p['name'].replace('-','_'),num(p['lo']),num(p['hi']),p['curve'],' '+p['unit'] if p['unit'] else '') for p in x['params']]
    by=re.sub(r'\s+',' ',x['credit']).strip(); put('instrument',NICE.get(x['bank'],x['bank'].title()),x['label'],'from '+x['source']+(', '+by if by and by!=x['source'] else '')+how,r,c)
for n in('blank instrument','blank effect'): shutil.copy(H+'/'+n+'.scd',W); made.append(n)
if '--texts' in sys.argv: sys.exit()
t=open(H+'/../twinlane.scd').read(); i=t.index('portal = { |f|'); j=t.index('\n};\n',i)+3; open(W+'/portal.scd_','w').write('('+t[i+9:j-1]+')')
subprocess.run(['sclang',H+'/compile.scd'],env=dict(os.environ,W=W,QT_QPA_PLATFORM='offscreen',QTWEBENGINE_DISABLE_SANDBOX='1'),timeout=600,stdout=open(W+'/log.txt','w'),stderr=subprocess.STDOUT)
shutil.copy(W+'/tl_copy.scsyndef_',H+'/tl_copy.scsyndef')
with zipfile.ZipFile(H+'/scpatches.zip','w',zipfile.ZIP_DEFLATED,compresslevel=9) as o:
    good=0
    for n in made:
        d=W+'/'+n+'.scsyndef'
        if not os.path.exists(d): print('NOT COMPILED',n); continue
        for e in('.scd','.scsyndef'): i=zipfile.ZipInfo(n+e,(2026,1,1,0,0,0)); i.compress_type=zipfile.ZIP_DEFLATED; o.writestr(i,open(W+'/'+n+e,'rb').read())
        good+=1
print(good,'of',len(made)); print(os.path.getsize(H+'/scpatches.zip'))
