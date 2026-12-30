import hashlib, json, subprocess as sp, os
from pathlib import Path
from struct import pack as P, pack_into, unpack_from
os.chdir(Path(__file__).resolve().parents[1])
build=Path("build")
build.mkdir(exist_ok=True)
Path("dist").mkdir(exist_ok=True)
def run(*a, **kw):
    return sp.run(a,check=True,**kw)
def version(filename):
    def utf(s):
        return (s+"\0").encode("utf-16le")
    def align(b):
        return b+bytes(-len(b)%4)
    def block(k,v=b"",kids=(),text=True):
        raw=align(bytes(6)+utf(k))+v
        for child in kids:
            raw=align(raw)+child
        return P("<HHH",len(raw),len(v)//(2 if text else 1),int(text))+raw[6:]
    fixed=P("<13I",0xfeef04bd,65536,11<<16,1<<16,11<<16,1<<16,63,0,0x40004,1,0,0,0)
    table=block("040904B0",kids=[block(k,utf(v)) for k,v in [
        ("InternalName",filename),("FileDescription",{"Pulse":"Pulse Process Manager","PulseSetup":"Pulse Setup","PulseCheck":"Pulse Diagnostics"}[filename]),("ProductName","Pulse"),
        ("FileVersion","11.0.1.0"),("ProductVersion","11.0.1.0"),("OriginalFilename",filename+".exe")]])
    tr=block("Translation",P("<HH",1033,1200),text=False)
    return block("VS_VERSION_INFO",fixed,[block("StringFileInfo",kids=[table]),block("VarFileInfo",kids=[tr])],False)

def icons():
    raw=Path("assets/pulse.ico").read_bytes()
    assert unpack_from("<HHH",raw)==(0,1,7)
    grp=raw[:6]
    data={}
    for i,side in enumerate((16,24,32,48,64,128,256)):
        pos=6+i*16
        w,h,_,_,planes,bits,size,off=unpack_from("<BBBBHHII",raw,pos)
        assert w==h==side%256 and off+size<=len(raw)
        grp+=raw[pos:pos+12]+P("<H",i+1)
        data[i+1]={1033:raw[off:off+size]}
    return {3:data,14:{1:{1033:grp}},24:{1:{1033:Path("assets/app.manifest").read_bytes()}}}

def resources(data,output):
    section=bytearray()
    reloc=bytearray()
    def tree(node):
        off=len(section)
        if isinstance(node,bytes):
            reloc.extend(P("<IIH",off,0,3))
            section.extend(P("<IIII",off+16,len(node),0,0)+node+bytes(-len(node)%4))
            return off
        section.extend(P("<IIIHH",0,0,0,0,len(node))+bytes(len(node)*8))
        for i,k in enumerate(sorted(node)):
            ref=tree(node[k])
            pack_into("<II",section,off+16+8*i,k,ref)
        return off|0x80000000
    tree(data)
    obj=P("<HHIIIHH",0x8664,1,0,60+len(section)+len(reloc),1,0,0)
    obj+=P("<8sIIIIIIHHI",b".rsrc",0,0,len(section),60,60+len(section),0,len(reloc)//10,0,0x40300040)
    obj+=section+reloc+P("<8sIhHBBI",b".rsrc",0,1,0,3,0,4)
    output.write_bytes(obj)

def compile_target(src,filename,setup):
    obj=build/(src+".o")
    run("gcc","-O2","-std=c17","-Wall","-Wextra","-Werror","-Wno-unused-function",
        "-mabi=ms","-fno-asynchronous-unwind-tables","-mno-red-zone","-fshort-wchar","-fno-ident",
        "-ffreestanding","-fno-builtin","-fno-strict-aliasing","-fstack-clash-protection",
        "-maccumulate-outgoing-args","-DPULSE_GNU","-fstack-protector-strong","-mstack-protector-guard=global","-fno-merge-constants","-c",("tests/integration.c" if src=="integration" else "src/"+src+".c"),"-o",obj)
    undefined=set(line.split()[-1] for line in sp.check_output(["nm","-u",obj],text=True).splitlines())
    libs=[]
    for dll,chunk in json.loads(Path("tools/imports.json").read_text()).items():
        functions=set(chunk)&undefined
        if not functions: continue
        undefined-=functions
        names=sorted(functions)
        lib=build/(src+"_"+dll+".lib")
        definition=lib.with_suffix(".def")
        definition.write_text("LIBRARY "+dll+".dll\nEXPORTS\n"+"\n".join(names)+"\n")
        stub=build/"symbols.o"
        run("as","--64","-o",stub,input="".join(".globl "+n+"\n"+n+": ret\n" for n in names),text=True)
        run("ld","-m","i386pep","--no-insert-timestamp","--dll",definition,stub,"--out-implib",lib,"-o",build/"symbols.dll")
        libs.append(lib)
    assert not undefined,undefined
    data=icons()
    data[16]={1:{1033:version(filename)}}
    if src=="main":
        assets=[Path("assets",name).read_bytes() for name in ("PresentMon-2.6.1-x64.exe","PresentMon-LICENSE.txt","PresentMon-THIRD_PARTY.txt")]
        if hashlib.sha256(assets[0]).hexdigest()!="809c339627136cb618b1c702a330045614d90bed42a9a4c74f0d817d8142845a":
            raise ValueError("Unexpected PresentMon binary")
        data[10]={102+i:{1033:raw} for i,raw in enumerate(assets)}
    if setup:data[10]={101:{1033:Path("dist/Pulse.exe").read_bytes()}}
    res=build/(src+".res.o")
    resources(data,res)
    run("ld","-m","i386pep","-s","--no-insert-timestamp","--dynamicbase","--nxcompat","--high-entropy-va",
        "--stack","8388608,131072","--subsystem","windows:6.0","--major-os-version","6","-e","start",
        obj,res,*libs,"-o","dist/"+filename+".exe")
compile_target("main","Pulse",False)
compile_target("setup","PulseSetup",True)
compile_target("integration","PulseCheck",False)

Path("Pulse.exe").write_bytes(Path("dist/Pulse.exe").read_bytes())
