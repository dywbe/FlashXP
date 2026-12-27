"""Rebuild with Python 3, gcc -m32 and GNU Binutils (i386pe). No MinGW runtime."""
import os,subprocess,re,shutil,zlib
from pathlib import Path
src=Path(__file__).resolve().parent
os.chdir(src.parent)
work=Path('work');work.mkdir(exist_ok=True)
out=Path('out');out.mkdir(exist_ok=True)
def run(*a,stdin=None):
    return subprocess.run(a,input=stdin,text=True,check=True,stdout=subprocess.PIPE).stdout
roots=['IDENT/bin/2KXP','AHCINT/bin/2KXP','NVMEWIN/releases/rdc-nvmewin-3.6/2KXP']
sym=[];parts=[];asm=['.section .rdata,"a"']
for k,root in enumerate(roots,1):
    for p in sorted(Path(root).rglob('*')):
        if p.suffix.lower() not in ('.sys','.inf','.dll'):continue
        rel=str(p.relative_to(root))
        assert not rel.startswith(('floppy','amd64'))
        data=p.read_bytes()
        if p.suffix.lower()=='.inf':
            data=data.replace(b'\r\n',b'\n').replace(b'\n',b'\r\n')
            p=work/p.name
            p.write_bytes(data)
        s='data'+str(len(parts))
        sym.append('extern const B '+s+'[];')
        asm+=['.globl _'+s,'_'+s+':','.incbin "'+p.as_posix()+'"']
        parts.append('{%d,"%s",%s,%d,0x%08xu}'%(k,rel.replace('/','\\\\'),s,len(data),zlib.crc32(data)))
assert len(parts)==15,parts
(work/'payload.h').write_text('\n'.join(sym)+'\ntypedef struct{U k; S name; const B *bytes; U size,crc;}Part;\nstatic const Part parts[]={\n'+',\n'.join(parts)+'};\n')
run('as','--32','-o','work/payload.o',stdin='\n'.join(asm)+'\n')
run('gcc','-std=c11','-m32','-march=i486','-Os','-fleading-underscore','-fno-pie','-fno-stack-protector','-ffreestanding','-fno-ident','-fno-asynchronous-unwind-tables','-mno-sse','-mpreferred-stack-boundary=2','-fexec-charset=CP1252','-Wall','-Wextra','-Werror','-Iwork','-c','code/flash.c','-o','work/xp.o')
libraries=[]
for block in re.split(r'^/\* ([a-z0-9]+) \*/\s*$',(src/'win32.h').read_text(),flags=re.M)[1:]: 
    if '\n' not in block:
        dll=block.upper(); continue
    exports=re.findall(r'^(?:\w+ (?:\*?API )?)(\w+)\(',block,re.M)
    assert exports
    name='work/'+dll
    Path(name+'.def').write_text('LIBRARY '+dll+'.dll\nEXPORTS\n'+'\n'.join(exports)+'\n')
    stub='\n'.join('.globl _'+f+'\n_'+f+':' for f in exports)+'\nret\n'
    run('as','--32','-o','work/stub.o',stdin=stub)
    run('ld','-mi386pe','--no-insert-timestamp','--dll','-e','0','-o',name+'.dll','--out-implib',name+'.a','work/stub.o',name+'.def')
    Path(name+'.dll').unlink() # only import libraries enter the link
    libraries.append(name+'.a')
target='out/Installer.exe'
run('ld','-mi386pe','-s','--no-insert-timestamp','--subsystem','windows:5.01','--major-os-version','5','--minor-os-version','1','-e','_start','--stack','2097152,131072','-o',target,'work/xp.o','work/payload.o',*libraries)
print(target,Path(target).stat().st_size)
