"""Static checks for FlashXP. No device I/O, no driver execution."""
import os,subprocess,re,hashlib,struct
from pathlib import Path
os.chdir(Path(__file__).resolve().parent.parent)
EXE=Path('out/Installer.exe')
exe=EXE.read_bytes()
def sha(d): return hashlib.sha256(d).hexdigest()
def pe(d,st):
    u=lambda o:struct.unpack_from('<I',d,o)[0]
    w=lambda o:struct.unpack_from('<H',d,o)[0]
    assert d[:2]==b'MZ'
    pe=u(60); opt=pe+24
    assert d[pe:pe+4]==b'PE\0\0' and w(pe+4)==0x14c and w(opt)==267
    assert (w(opt+48),w(opt+50))<=(5,1) and w(opt+68)==st
    c=opt+64
    padded=d[:c]+b'\0'*4+d[c+4:]+b'\0'*(len(d)%2)
    s=sum(x[0] for x in struct.iter_unpack('<H',padded))
    while s>>16:s=(s&65535)+(s>>16)
    assert s+len(d)==u(c),(hex(s+len(d)),hex(u(c)))
    end=0;entry=False
    for i in range(w(pe+6)):
        sec=opt+w(pe+20)+40*i
        vlen,rva,sz,raw=struct.unpack_from('<4I',d,sec+8)
        assert sz+raw<=len(d)
        if rva<=u(opt+16)<rva+vlen:
            assert u(sec+36)&0x20000000
            entry=True
        end=max(end,sz+raw)
    assert entry
pe(exe,2)
print(EXE,sha(exe))
report=subprocess.check_output(['objdump','-p',EXE],text=True)
assert {x.upper() for x in re.findall('DLL Name: (.+)',report)}=={x+'.DLL' for x in ('KERNEL32','GDI32','USER32','ADVAPI32','CFGMGR32','SHELL32','SETUPAPI')}
for api in ('RegSetValue','SetupCopyOEMInf','UpdateDriverForPlugAndPlayDevices','CreateService','WinExec','CreateProcess','URLDownloadToFile','LoadLibrary','DeviceInstall'):
    assert api not in report
for root in ('IDENT/bin/2KXP','AHCINT/bin/2KXP','NVMEWIN/releases/rdc-nvmewin-3.6/2KXP'):
    root=Path(root)
    for p in sorted(root.glob('*.*')):
        data=p.read_bytes()
        if p.suffix.lower()=='.inf':
            data=data.replace(b'\r\n',b'\n').replace(b'\n',b'\r\n')
            assert b'[Version]' in data and exe.count(data)==1
        else:
            assert data==(root/'i386'/p.name).read_bytes() and exe.count(data)==2
            pe(data,1 if p.suffix.lower()=='.sys' else 2)
        if str(root).startswith('NVMEWIN'):
            assert sha(data) in (root.parent/'README.txt').read_text()
        print(p.name,sha(data))
print('PE32, headers, checksums, imports and 15 embedded files checked.')
