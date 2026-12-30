from pathlib import Path
from struct import unpack_from
import hashlib
import xml.etree.ElementTree as ET
import os
os.chdir(Path(__file__).resolve().parents[1])
def check(file):
    b=file.read_bytes()
    def read(offset,fmt):
        return unpack_from("<"+fmt,b,offset)
    def u32(i):
        return read(i,"I")[0]
    pe=u32(60)
    assert b[:2]==b"MZ" and b[pe:pe+4]==b"PE\0\0"
    machine,n=read(pe+4,"HH")
    assert machine==0x8664
    opt=pe+24
    assert read(opt,"H")[0]==523
    assert read(opt+68,"H")[0] in (2,3)
    assert read(opt+70,"H")[0]&0x160==0x160
    base=read(opt+24,"Q")[0]
    extent=u32(opt+56)
    start=opt+read(pe+20,"H")[0]
    sections=[]
    for i in range(n):
        pos=start+40*i
        length,rva,raw,offset=read(pos+8,"IIII")
        assert not raw or offset+raw<=len(b)
        perms=u32(pos+36)
        assert perms&0xa0000000!=0xa0000000
        sections.append((rva,length,offset,raw,perms))
    def at(r):
        for v,s,o,z,p in sections:
            if v<=r<v+z:
                return o+r-v
        raise AssertionError(hex(r))
    def name(r):
        pos=at(r)
        return b[pos:b.index(b"\0",pos)].decode("ascii")
    entry=u32(opt+16)
    assert any(v<=entry<v+s and p&0x20000000 for v,s,o,z,p in sections)
    imp=at(u32(opt+120))
    imports=set()
    while u32(imp+12):
        dll=name(u32(imp+12)).lower()
        assert dll in {"kernel32.dll","user32.dll","shell32.dll","msvcrt.dll","gdi32.dll",
                       "advapi32.dll","powrprof.dll","dwmapi.dll","ole32.dll","bcrypt.dll"}
        thunk=at(u32(imp) or u32(imp+16))
        while True:
            ref=read(thunk,"Q")[0]
            if not ref:break
            imports.add(name(ref+2))
            thunk+=8
        imp+=20
    assert "MessageBoxW" in imports and ("GetModuleFileNameW" in imports or "FindResourceW" in imports)
    res=at(u32(opt+128))
    def resource(kind,num):
        off=0
        for key in [kind,num,None]:
            named,ids=read(res+off+12,"HH")
            directory=dict(read(res+off+16+8*i,"II") for i in range(named+ids))
            value=directory[key] if key else next(iter(directory.values()))
            off=value&0x7fffffff
        data,size=read(res+off,"II")
        raw=at(data)
        return b[raw:raw+size]
    assert u32(pe+12)==0 and u32(pe+16)==0
    assert u32(opt+112+6*8)==0
    assert "BCryptGenRandom" in imports
    official=Path("assets/PresentMon-2.6.1-x64.exe").read_bytes()
    assert hashlib.sha256(official).hexdigest()=="809c339627136cb618b1c702a330045614d90bed42a9a4c74f0d817d8142845a"
    assert b.count(official)==(0 if file.name=="PulseCheck.exe" else 1)
    # Intel's original resource retains its upstream CodeView record.
    pulse_bytes=b.replace(official,b"")
    assert not any(token in pulse_bytes for token in (b".pdb",b"/workspace/",b"RSDS"))
    ico=Path("assets/pulse.ico").read_bytes()
    group=resource(14,1)
    assert group[:6]==ico[:6] and unpack_from("<H",group,4)[0]==7
    for i in range(7):
        a,bpos=6+14*i,6+16*i
        assert group[a:a+12]==ico[bpos:bpos+12]
        size,offset=unpack_from("<II",ico,bpos+8)
        assert resource(3,unpack_from("<H",group,a+12)[0])==ico[offset:offset+size]
    ET.fromstring(resource(24,1))
    assert b'asInvoker' in resource(24,1)
    for t in (file.name,"11.0.1.0", "InternalName","FileDescription","ProductName"):
        assert t.encode("utf-16le") in resource(16,1)
    if file.name=="PulseSetup.exe":
        assert resource(10,101)==Path("dist/Pulse.exe").read_bytes()
    if file.name=="Pulse.exe":
        assert Path("Pulse.exe").read_bytes()==b
        pm=resource(10,102)
        assert pm==Path("assets/PresentMon-2.6.1-x64.exe").read_bytes()
        assert len(pm)==980320 and hashlib.sha256(pm).hexdigest()=="809c339627136cb618b1c702a330045614d90bed42a9a4c74f0d817d8142845a"
        assert resource(10,103)==Path("assets/PresentMon-LICENSE.txt").read_bytes()
        assert resource(10,104)==Path("assets/PresentMon-THIRD_PARTY.txt").read_bytes()
        assert {"BCryptHash","BCryptOpenAlgorithmProvider","BCryptCloseAlgorithmProvider"}<=imports
        assert "Choose PresentMon CLI".encode("utf-16le") not in b
        assert "msBetweenPresents".encode("ascii") in b
        assert all(("--"+arg).encode("utf-16le") in pm for arg in ("output_stdout","v1_metrics","no_console_stats","no_track_input","timed","terminate_after_timed","terminate_on_proc_exit","session_name","terminate_existing_session","process_id"))
        print("PASS - embedded PresentMon CLI 2.6.1 x64, official SHA-256, license notices and command options")
        assert "Pulse Process Manager".encode("utf-16le") in resource(16,1)
        assert {"IsProcessCritical","QueryFullProcessImageNameW","Shell_NotifyIconW","SetProcessAffinityMask",
                "PowerEnumerate","SetPriorityClass","SetProcessPriorityBoost"}<=imports
    reloc,size=read(opt+152,"II")
    count=0
    if reloc:
        pos=at(reloc)
        end=pos+size
        while pos<end:
            page,length=read(pos,"II")
            assert 8<=length<=end-pos
            for i in range(pos+8,pos+length,2):
                value=read(i,"H")[0]
                if not value:continue
                assert value>>12==10
                dest=read(at(page+(value&4095)),"Q")[0]
                assert base<=dest<base+extent
                count+=1
            pos+=length
    print(f"PASS {file.name} - {len(b)} bytes, x64, {len(imports)} imports, {count} base relocations")
    return hashlib.sha256(b).hexdigest()+"  "+file.name
files=[Path("dist")/f for f in ("Pulse.exe","PulseSetup.exe","PulseCheck.exe")]
lines=[check(file) for file in files]
Path("dist/SHA256SUMS.txt").write_text("\n".join(lines)+"\n",encoding="ascii")
print("Installer payload matches Pulse.exe byte for byte.")
