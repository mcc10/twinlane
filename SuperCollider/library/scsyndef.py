import struct,glob,os,re,json,collections
def parse(b):
    p=[0]
    def rd(f):
        v=struct.unpack_from('>'+f,b,p[0]); p[0]+=struct.calcsize('>'+f); return v[0]
    def s():
        n=rd('B'); v=b[p[0]:p[0]+n].decode('latin1'); p[0]+=n; return v
    assert b[:4]==b'SCgf'; p[0]=4; ver=rd('i'); I='i' if ver>=2 else 'h'; rd('h'); name=s(); 
    for _ in range(rd(I)): rd('f')
    vals=[rd('f') for _ in range(rd(I))]; names=[]
    for _ in range(rd(I)): n=s(); names.append((rd(I),n))
    ug=[]
    for _ in range(rd(I)):
        n=s(); rate=rd('b'); ni=rd(I); no=rd(I); sp=rd('h'); 
        for _ in range(ni): rd(I); rd(I)
        for _ in range(no): rd('b')
        ug.append(n)
    names.sort(); out=[]
    for i,(at,n) in enumerate(names):
        end=names[i+1][0] if i+1<len(names) else len(vals); out.append((n,vals[at],end-at))
    return ver,name,out,ug
def quicken(b,ugen='Normalizer',inlet=2,value=0.001):
    """Gives a UGen's input a new constant: the look-ahead of Sonic Pi's Normalizer delays every note by twice its time."""
    ver=struct.unpack_from('>i',b,4)[0]; w=4 if ver>=2 else 2; f='>i' if w==4 else '>h'; g=lambda p: struct.unpack_from(f,b,p)[0]
    p=10; p+=1+b[p]; at=p; n=g(p); p+=w; consts=p+4*n; p=consts; np=g(p); p+=w+4*np; nn=g(p); p+=w
    for _ in range(nn): p+=1+b[p]; p+=w
    nu=g(p); p+=w; out=bytearray(b); hit=0
    for _ in range(nu):
        l=b[p]; name=b[p+1:p+1+l].decode(); p+=1+l+1; ni=g(p); p+=w; no=g(p); p+=w+2
        for k in range(ni):
            if name==ugen and k==inlet and g(p)==-1: struct.pack_into(f,out,p+w,n); hit+=1
            p+=2*w
        p+=no
    if not hit: return b
    struct.pack_into(f,out,at,n+1); return bytes(out[:consts])+struct.pack('>f',value)+bytes(out[consts:])
if __name__=='__main__':
    c=collections.Counter(); u=collections.Counter()
    for f in sorted(glob.glob('out/*.scsyndef')):
        ver,name,ctl,ug=parse(open(f,'rb').read())
        for n,v,k in ctl: c[n]+=1
        for x in set(ug): u[x]+=1
    print(len(c),sorted(c.items(),key=lambda x:-x[1])[:260]); print(sorted(u))
