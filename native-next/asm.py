import ctypes as c,re,sys
L=c.CDLL('libLLVM-19.so')
P=c.c_void_p; S=c.c_char_p; I=c.c_int; R=c.byref
def api(n,r,*a):
 f=getattr(L,'LLVM'+n); f.restype=r;f.argtypes=a;return f
for name in ['TargetInfo','Target','TargetMC','AsmPrinter','AsmParser']:api('InitializeX86'+name,None)()
triple=b'x86_64-pc-windows-msvc'
target=P();err=S()
assert not api('GetTargetFromTriple',I,S,P,P)(triple,R(target),R(err))
machine=api('CreateTargetMachine',P,P,S,S,S,I,I,I)(target,triple,b'x86-64',b'',2,0,0)
mod=api('ModuleCreateWithName',P,S)(b'ypm')
api('SetTarget',None,P,S)(mod,triple)
s=open('main.s').read()
s=re.sub(r'^[ \t]*\.(?:type|size|ident|file|hidden|local|cfi_\w+).*$', '',s,flags=re.M)
s=re.sub(r'\.section\s+\.rodata.*','.section .rdata,"dr"',s)
s=re.sub(r'\.section\s+\.note.*','',s)
s=re.sub(r'\.section\s+\.data.rel.*','.data',s)
s=re.sub(r"\.comm\s+([\w.]+),(\d+),\d+",r".lcomm \1,\2,16",s)
b=s.encode()
api('SetModuleInlineAsm2',None,P,S,c.c_size_t)(mod,b,len(b))
if api('TargetMachineEmitToFile',I,P,P,S,I,P)(machine,mod,b'main.obj',1,R(err)):raise Exception(err.value)
