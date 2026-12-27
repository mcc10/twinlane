"""Turns a compiled SynthDef back into SuperCollider code that reads well. For the synths that were written in another language (Overtone)."""
import struct,re
UN={0:'neg',5:'abs',8:'ceil',9:'floor',10:'frac',11:'sign',12:'squared',13:'cubed',14:'sqrt',15:'exp',16:'reciprocal',17:'midicps',18:'cpsmidi',19:'midiratio',20:'ratiomidi',21:'dbamp',22:'ampdb',23:'octcps',24:'cpsoct',25:'log',26:'log2',27:'log10',28:'sin',29:'cos',30:'tan',31:'asin',32:'acos',33:'atan',34:'sinh',35:'cosh',36:'tanh',42:'distort',43:'softclip',48:'rectWindow',51:'triWindow',52:'ramp',53:'scurve'}
BI={0:'+',1:'-',2:'*',4:'/',5:'mod',6:'==',7:'!=',8:'<',9:'>',10:'<=',11:'>=',12:'min',13:'max',19:'round',20:'roundUp',21:'trunc',25:'pow',30:'ring1',31:'ring2',38:'thresh',41:'scaleneg',42:'clip2',43:'excess',44:'fold2',45:'wrap2'}
RATE={0:'ir',1:'kr',2:'ar',3:'dr'}
def read(b):
    p=[4]
    def rd(f): v=struct.unpack_from('>'+f,b,p[0])[0]; p[0]+=struct.calcsize('>'+f); return v
    def s(): n=rd('B'); v=b[p[0]:p[0]+n].decode('latin1'); p[0]+=n; return v
    ver=rd('i'); I='i' if ver>=2 else 'h'; rd('h'); name=s(); C=[rd('f') for _ in range(rd(I))]; V=[rd('f') for _ in range(rd(I))]; N=[]
    for _ in range(rd(I)): n=s(); N.append((rd(I),n))
    U=[]
    for _ in range(rd(I)):
        n=s(); r=rd('b'); ni=rd(I); no=rd(I); sp=rd('h'); ins=[(rd(I),rd(I)) for _ in range(ni)]; outs=[rd('b') for _ in range(no)]; U.append((n,r,ins,outs,sp))
    return name,C,V,sorted(N),U
def num(x):
    if x!=x: return '0'
    s='%.7g'%x
    if 'e' in s: s=repr(round(x,12)) if abs(x)>1e-9 else '%.7g'%x
    if s in('inf','-inf'): return s
    return s[:-2] if s.endswith('.0') else s
def code(b,rename=lambda n:n.replace('-','_'),start={}):
    name,C,V,N,U=read(b); V=[start.get(dict(N).get(k),v) for k,v in enumerate(V)]; ctl={at:n for at,n in N}
    base={}
    for i,(n,r,ins,outs,sp) in enumerate(U):
        if n in('Control','AudioControl','TrigControl','LagControl'):
            for k in range(len(outs)): base[(i,k)]=rename(ctl.get(sp+k,'p%d'%(sp+k)))
    # Overtone's slides: an envelope from a value to itself, in no time. The value alone does the same
    alias={}
    def isslide(x): return x in base and '_slide' in base[x]
    for i,(n,r,ins,outs,sp) in enumerate(U):
        if n=='EnvGen' and len(ins)==13 and ins[5]==ins[9]: alias[(i,0)]=ins[5]
        if n=='VarLag' and isslide(ins[1]): alias[(i,0)]=ins[0]
    def true(x):
        while x in alias: x=alias[x]
        return x
    U=[(n,r,[true(x) for x in ins],outs,sp) for n,r,ins,outs,sp in U]
    live=set(); todo=[i for i,u in enumerate(U) if not u[3] or u[0] in('DetectSilence','FreeSelf','FreeSelfWhenDone') or (u[0]=='EnvGen' and (i,0) not in alias and not (u[2][4][0]==-1 and C[u[2][4][1]]==0))]
    while todo:
        i=todo.pop()
        if i in live: continue
        live.add(i); todo+=[x[0] for x in U[i][2] if x[0]>=0]
    uses={}
    for i,u in enumerate(U):
        if i not in live: continue
        for x in u[2]:
            if x[0]>=0: uses[x]=uses.get(x,0)+1
    dflt={rename(n):V[at] for at,n in N}; gone=set()
    expr={}; lines=[]; names={}; count={}
    short={'SinOsc':'sine','Saw':'saw','Pulse':'pulse','LFSaw':'saw','LFTri':'tri','LFPulse':'pulse','EnvGen':'env','RLPF':'low','LPF':'low','HPF':'high','RHPF':'high','Pan2':'out','VarLag':'lag','Select':'choice','WhiteNoise':'noise','PinkNoise':'noise','BrownNoise':'noise','Normalizer':'level','FreeVerb':'verb','GVerb':'verb','BPF':'band','BinaryOpUGen':'x','UnaryOpUGen':'x','MulAdd':'x','Klank':'ring','LFNoise1':'drift','LFNoise0':'step','Compander':'comp','DelayC':'delay','CombC':'comb','Hasher':'chance','LFCub':'sine','SyncSaw':'saw','Mix':'mix'}
    def ref(x,tight=0):
        i,k=x
        if i==-1: s=num(C[k]); return '('+s+')' if tight>1 and s[0]=='-' else s
        if x in base: return base[x]
        if x in expr:
            s,lvl=expr[x]; return '('+s+')' if lvl<tight else s
        return names[i] if len(U[i][3])<2 else '%s[%d]'%(names[i],k)
    out=[]
    for i,(n,r,ins,outs,sp) in enumerate(U):
        if n in('Control','AudioControl','TrigControl','LagControl') or i not in live: continue
        lvl=9; a=ins
        if n=='BinaryOpUGen':
            o=BI[sp]; p,q=ref(a[0]),ref(a[1])
            if (o=='*' and (p=='1' or q=='1')) or (o=='+' and (p=='0' or q=='0')): k=1 if p in('1','0') and p==('1' if o=='*' else '0') else 0; expr[(i,0)]=(ref(a[k]),expr.get(a[k],(0,9))[1]); continue
            if o=='==' and '-1' in(p,q): expr[(i,0)]=('%s < 0'%ref(a[1 if p=='-1' else 0],2),1); continue
            if o in '+-*/' or o in('<','>','<=','>='): s='%s %s %s'%(ref(a[0],2),o,ref(a[1],2+(1 if o in('-','/') else 0)) if True else ''); lvl=2 if o=='*' else 1
            elif o in('==','!='): s="BinaryOpUGen('%s', %s, %s)"%(o,ref(a[0]),ref(a[1])); lvl=9
            else: s='%s.%s(%s)'%(ref(a[0],9),o,ref(a[1])); lvl=9
            if o in '+-*/': s='%s %s %s'%(ref(a[0],2),o,ref(a[1],2 if o in '*+' else 3)); lvl=1
        elif n=='UnaryOpUGen': s='%s.%s'%(ref(a[0],9),UN[sp])
        elif n=='MulAdd': s='(%s * %s) + %s'%(ref(a[0],2),ref(a[1],2),ref(a[2],2)); lvl=1
        elif n in('Sum3','Sum4'): s=' + '.join(ref(x,2) for x in a); lvl=1
        elif n=='EnvGen':
            g=[ref(x) for x in a]; e=g[5:]; st=e[0]; ns=int(float(e[1])); rel=e[2]; loop=e[3]; seg=[e[4+4*k:8+4*k] for k in range(ns)]
            NAMES={'0':'step','1':'lin','2':'exp','3':'sin','4':'wel','6':'sqr','7':'cub'}
            cv=['\\'+NAMES[q[2]] if q[2] in NAMES else (q[3] if q[2]=='5' else None) for q in seg]
            for k,q in enumerate(seg): # Overtone's env_curve picks the shape by number. Env takes a name, so it gets the one it starts with
                if cv[k] is None and q[2] in dflt: cv[k]='\\'+NAMES[str(int(dflt[q[2]]))]
            if None in cv: raise Exception('a shape that moves: '+str(seg))
            cs=cv[0] if len(set(cv))==1 else '['+', '.join(cv)+']'
            s='EnvGen.%s(Env([%s], [%s], %s%s), %s'%(RATE[r],', '.join([st]+[q[0] for q in seg]),', '.join(q[1] for q in seg),cs,'' if float(rel)<0 else ', '+rel+('' if float(loop)<0 else ', '+loop),g[0]); rest=[g[1],g[2],g[3],g[4]]; df=['1','0','1','0']; nm=['levelScale','levelBias','timeScale','doneAction']
            s+=''.join(', %s: %s'%(m,v) for m,v,d in zip(nm,rest,df) if v!=d)+')'
        elif n=='Select': s='Select.%s(%s, [%s])'%(RATE[r],ref(a[0]),', '.join(ref(x) for x in a[1:]))
        elif n=='VarLag': s='%s.varlag(%s)'%(ref(a[0],9),', '.join(ref(x) for x in a[1:]))
        elif n=='Klank':
            g=[ref(x) for x in a]; q=g[4:] ; k=len(q)//3; s='Klank.ar(`[[%s], [%s], [%s]], %s, %s, %s, %s)'%(', '.join(q[0::3]),', '.join(q[1::3]),', '.join(q[2::3]),g[0],g[1],g[2],g[3])
        elif n=='Out': s='Out.%s(%s, [%s])'%(RATE[r],ref(a[0]),', '.join(ref(x) for x in a[1:]))
        elif n in('Dseq','Drand','Dxrand','Dser','Dshuf'): g=[ref(x) for x in a]; s='%s([%s], %s)'%(n,', '.join(g[1:]),g[0])
        elif n=='LocalBuf': s='LocalBuf(%s, %s)'%(ref(a[1]),ref(a[0]))
        elif n=='MaxLocalBufs': continue
        elif n=='SampleRate' or n in('SampleDur','ControlRate','BlockSize','RadiansPerSample','ControlDur'): s=n+'.ir'
        elif n in('Rand','IRand','ExpRand','TRand','LinRand'): s='%s(%s)'%(n,', '.join(ref(x) for x in a)) if n!='TRand' else 'TRand.kr(%s)'%', '.join(ref(x) for x in a)
        elif n=='Balance2': s='Balance2.%s(%s)'%(RATE[r],', '.join(ref(x) for x in a))
        elif n in('LagUD',): s='LagUD.%s(%s)'%(RATE[r],', '.join(ref(x) for x in a))
        else: s='%s.%s(%s)'%(n,RATE[r],', '.join(ref(x) for x in a))
        if not outs: lines.append(s+';'); continue
        total=sum(uses.get((i,k),0) for k in range(len(outs)))
        noisy=n in('Rand','IRand','ExpRand','TRand','LinRand') or n.endswith('Noise')
        if len(outs)==1 and total==1 and len(s)<70: expr[(i,0)]=(s,lvl); continue
        if len(outs)==1 and total>1 and n in('SampleRate','SampleDur') : expr[(i,0)]=(s,9); continue
        w=short.get(n,re.sub(r'\d','',n[:1].lower()+n[1:])); count[w]=count.get(w,0)+1; v=w if count[w]==1 else w+str(count[w]); 
        while v in base.values(): count[w]+=1; v=w+str(count[w])
        names[i]=v; lines.append('%s = %s;'%(v,s))
    vs=list(names.values()); args=[]
    text='\n'.join(lines)
    for k,(at,n) in enumerate(N):
        if not re.search(r'\b%s\b'%re.escape(rename(n)),text): continue
        end=N[k+1][0] if k+1<len(N) else len(V); args.append('%s = %s'%(rename(n),num(V[at]) if end-at==1 else '#['+', '.join(num(x) for x in V[at:end])+']'))
    wrap=lambda xs,ind: (',\n'+ind).join(', '.join(xs[i:i+6]) for i in range(0,len(xs),6))
    return name,args,'SynthDef("%s", { |%s|\n\tvar %s;\n\t%s\n})'%(name,wrap(args,'\t'),wrap(vs,'\t\t'),'\n\t'.join(lines)) if vs else 'SynthDef("%s", { |%s|\n\t%s\n})'%(name,wrap(args,'\t'),'\n\t'.join(lines))
