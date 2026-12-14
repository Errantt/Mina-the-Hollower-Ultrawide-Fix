# Generate unique wildcarded AOB patterns for every address the fix needs (from the GOG exe).
import struct, re, sys, json
from capstone import *
from capstone.x86 import *
EXE=sys.argv[1]
d=open(EXE,'rb').read()
pe=struct.unpack_from('<I',d,0x3c)[0]; n=struct.unpack_from('<H',d,pe+6)[0]; so=pe+24+struct.unpack_from('<H',d,pe+20)[0]
secs=[struct.unpack_from('<8sIIII',d,so+i*40) for i in range(n)]
txt=[s for s in secs if s[0].startswith(b'.text')][0]
T=d[txt[4]:txt[4]+txt[3]]; TVA=txt[2]
md=Cs(CS_ARCH_X86,CS_MODE_64); md.detail=True
def text_at(rva,n): return T[rva-TVA:rva-TVA+n]
def pattern(rva, minlen=8, start=None):
    start=rva if start is None else start
    code=text_at(start,200)
    toks=[]; 
    for ins in md.disasm(code,0x140000000+start):
        b=list(ins.bytes); mask=[True]*len(b)
        if ins.disp_size==4 and any(op.type==CS_OP_MEM and op.mem.base==X86_REG_RIP for op in ins.operands):
            for i in range(ins.disp_offset,ins.disp_offset+4): mask[i]=False
        if ins.imm_size==4 and (ins.group(CS_GRP_JUMP) or ins.group(CS_GRP_CALL)) and ins.bytes[0] in (0xE8,0xE9,0x0F):
            for i in range(ins.imm_offset,ins.imm_offset+4): mask[i]=False
        toks += [('%02X'%x if m else '??') for x,m in zip(b,mask)]
        if len(toks)>=minlen:
            rx=b''.join(re.escape(bytes([int(t,16)])) if t!='??' else b'.' for t in toks)
            hits=[m.start() for m in re.finditer(rx,T,re.S)]
            if len(hits)==1:
                assert hits[0]==start-TVA
                return ' '.join(toks), rva-start
        if len(toks)>48: break
    return None
import subprocess
def starts_before(rva,k):
    a=0x140000000+rva
    o=subprocess.run(['objdump','-d','--no-show-raw-insn','-M','intel','--start-address=%d'%(a-120),'--stop-address=%d'%a,EXE],capture_output=True,text=True).stdout
    st=[int(m.group(1),16)-0x140000000 for m in re.finditer(r'^\s*([0-9a-f]+):',o,re.M)]
    return st[::-1][:k]
def find(rva,minlen):
    r=pattern(rva,minlen)
    if r: return r
    for st in starts_before(rva,12):
        r=pattern(rva,minlen+(rva-st),st)
        if r: return r
    raise Exception('no unique pattern at %x'%rva)
SITES={ # name: (rva, patch length)
 'chk':(0xa272ae,11),'mk':(0xa274b3,11),'scl':(0xa276fc,8),'cam':(0x960be4,5),'hud':(0x14bbe0,15),
 'clamp':(0x960b19,6),'clip':(0x14bac8,9),'hb':(0x235167,7),
 'nb0':(0x583E20,6),'nb1':(0x584910,7),'nb2':(0x584FB0,7),'nb3':(0x5854E0,11),'nb4':(0xA031E0,7),'nb5':(0x9FA490,7),
 'mw0':(0x583ECC,9),'mw1':(0x584963,9),'mw2':(0x585063,9),'mw3':(0x58553C,9),'mw4':(0xA03209,8),'mw5':(0x9FA8D7,9),
 'clampH':(0x960b44,6),'camY':(0x960c9d,9),'dmul':(0x1e0568,8),
 # instructions that reference globals: lea reg,[rip+disp32]
}
out=[]
for k,(rva,ln) in SITES.items():
    p,off=find(rva, max(ln,10))
    orig=text_at(rva,ln).hex(' ').upper()
    out.append((k,rva,ln,p,off,orig)); print(k,hex(rva),off,p,file=sys.stderr)
json.dump(out,open(sys.argv[2],'w'),indent=1)

import subprocess as sp
dis=open('/home/claude/dis.txt').read()
for k,tgt in [('refUI',0x145257100),('refHudCam',0x14108bab0),('refRectVt',0x140edd330),('refWorldCam',0x14108bc50)]:
    cands=[int(m.group(1),16)-0x140000000 for m in re.finditer(r'^\s*([0-9a-f]+):\t(?:48|4c) 8d [0-9a-f]{2} .{12}\s*\tlea .*# 0x%x$'%tgt,dis,re.M)]
    done=False
    for c in cands:
        try:
            p,off=find(c,10)
        except Exception: continue
        out.append((k,c,7,p,off,text_at(c,7).hex(' ').upper())); print(k,hex(c),off,p,file=sys.stderr); done=True; break
    assert done,k
json.dump(out,open(sys.argv[2],'w'),indent=1)
