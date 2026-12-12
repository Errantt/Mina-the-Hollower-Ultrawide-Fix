# Translate the CE Auto Assembler cave (v39 table) into GNU as Intel syntax.
import re, sys
ct=open(sys.argv[1],encoding='utf-8').read()
body=ct[ct.index('\nminaCave:\n')+1:ct.index('\nminaChk:\n  jmp chkCode')]
REGS=set('''rax rbx rcx rdx rsi rdi rbp rsp r8 r9 r10 r11 r12 r13 r14 r15 eax ebx ecx edx esi edi ebp esp
r8d r9d r10d r11d r12d r13d r14d r15d ax bx cx dx al bl cl dl r8b r9b'''.split()+['xmm%d'%i for i in range(16)])
KW={'dword','qword','byte','word','ptr'}
EXT=set()
def sym_exe(m):
    off=m.group(1)
    if off is None: EXT.add('EXE_BASE'); return 'EXE_BASE'
    n='EXE_%X'%int(off,16); EXT.add(n); return n
def conv_num(tok):
    if tok.startswith('#'): return str(int(tok[1:]))
    return '0x'+tok
def conv_expr(e, inmem):
    e=re.sub(r'"?MinaTheHollower\.exe"?(?:\+([0-9A-Fa-f]+))?',sym_exe,e)
    toks=re.split(r'([\[\]+\-*,\s])',e)
    out=[]; hassym=False
    for t in toks:
        if t=='' : continue
        if re.fullmatch(r'#\d+',t): out.append(conv_num(t)); continue
        if t.lower() in REGS or t.lower() in KW or not re.fullmatch(r'[A-Za-z0-9_@]+',t): out.append(t); continue
        if re.fullmatch(r'[0-9A-Fa-f]+',t) and not re.fullmatch(r'[A-Za-z_].*',t) or re.fullmatch(r'[0-9][0-9A-Fa-f]*',t):
            # scale factors stay decimal
            if out and out[-1]=='*': out.append(t)
            else: out.append(conv_num(t))
            continue
        if re.fullmatch(r'[0-9A-Fa-f]+',t) and t not in LABELS:
            out.append(conv_num(t)); continue
        if t=='@f': out.append('1f'); continue
        if t=='@b': out.append('1b'); continue
        hassym=True; out.append(t)
    return ''.join(out), hassym
# --- release-only additions (applied to the CE source before translation) ---
def rp(old,new):
    global body
    assert body.count(old)==1,old; body=body.replace(old,new)
# width cap for the automatic width (0 = no cap); 32:9 needs it off
rp("  mov eax,#256\nhaveBase:\n","  mov eax,#256\n  mov ecx,[maxw]\n  test ecx,ecx\n  jz haveBase\n  cmp eax,ecx\n  jle haveBase\n  mov eax,ecx\nhaveBase:\n")
rp("minaCave:\nbasew:\n","minaCave:\nmaxw:\n  dd 0\nbasew:\n")
body=body.replace('minaCave:\n','',1)
LABELS=set(re.findall(r'^([A-Za-z_][A-Za-z0-9_]*):',body,re.M))
lines=[]
for raw in body.split('\n'):
    l=raw.split('//')[0].strip()
    if not l: continue
    if l=='@@:': lines.append('1:'); continue
    m=re.fullmatch(r'([A-Za-z_][A-Za-z0-9_]*):',l)
    if m: lines.append(l); continue
    m=re.fullmatch(r'(dd|dq|db)\s+(.*)',l)
    if m:
        kind,args=m.groups(); vals=[a.strip() for a in args.replace(',',' ').split()] if kind=='db' else [a.strip() for a in args.split(',')]
        if kind=='db': lines.append('  .byte '+','.join('0x'+v for v in vals)); continue
        for v in vals:
            if v.startswith('(float)'): lines.append('  .float '+v[7:])
            else: lines.append(('  .long ' if kind=='dd' else '  .quad ')+conv_num(v))
        continue
    m=re.fullmatch(r'(\w+)\s*(.*)',l); op,rest=m.groups()
    # split operands at top-level commas
    ops=[];depth=0;cur=''
    for ch in rest:
        if ch=='[':depth+=1
        if ch==']':depth-=1
        if ch==',' and depth==0: ops.append(cur);cur=''
        else: cur+=ch
    if cur.strip(): ops.append(cur)
    nops=[]
    for o in ops:
        o=o.strip()
        if '[' in o:
            pre,inner=o.split('[',1); inner=inner.rstrip(']')
            ie,hs=conv_expr(inner,True)
            if hs: ie='rip+'+ie
            nops.append(pre+'['+ie+']')
        else:
            oe,hs=conv_expr(o,False)
            if op=='mov' and hs and oe.startswith('EXE_'):
                op='lea'; oe='[rip+'+oe+']'
            nops.append(oe)
    lines.append('  '+op+' '+', '.join(nops))
src='.intel_syntax noprefix\n.text\n.globl cave_start\ncave_start:\n'
pass
src+='\n'.join(lines)+'\n'
open(sys.argv[2],'w').write(src)
print('externs:',sorted(EXT),file=sys.stderr)
