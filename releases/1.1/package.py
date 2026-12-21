"""Check the 1.1 installer against the published 1.0 resources and pack PengVIn.
Run from a clean, built checkout on Linux x64 with Python 3 and pefile:
python releases/1.1/package.py path/to/1.0.exe path/to/1.1.exe output.zip
"""
import io, sys, zipfile, hashlib, pefile, ctypes
from pathlib import Path as P
if not __debug__:
    raise RuntimeError("Keep assertions enabled for release verification")

def pe(path):
    obj=pefile.PE(str(path), fast_load=True)
    obj.parse_data_directories([pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_RESOURCE']])
    assert obj.FILE_HEADER.Machine==0x8664 and obj.OPTIONAL_HEADER.Subsystem==2
    entries={}
    for typ in obj.DIRECTORY_ENTRY_RESOURCE.entries:
        if typ.id not in (10,24):continue
        for entry in typ.directory.entries:
            rec=entry.directory.entries[0].data.struct
            entries[entry.id]=obj.get_data(rec.OffsetToData,rec.Size)
    return obj,entries
def sha(b):return hashlib.sha256(b).hexdigest()
prev,base=pe(sys.argv[1])
cur,data=pe(sys.argv[2])
ff=cur.VS_FIXEDFILEINFO[0]
assert (ff.FileVersionMS,ff.FileVersionLS,ff.ProductVersionMS,ff.ProductVersionLS)==(0x10001,0,0x10001,0)
st=cur.FileInfo[0][0].StringTable[0].entries
assert st[b'FileVersion']==st[b'ProductVersion']==b'1.1'
assert b'version="1.1.0.0"' in data[1]
assert set(data)==set(base)=={1,*range(101,110)}
assert all(base[k]==data[k] for k in (101,103,104,105,106,108,109))
assert sha(base[102])=='0496bf49c9c9912214a38663bc24370ca1c2d7eeac102ebb4402b3c1b5ed696a'
assert sha(data[102])=='e00006a8cb076f1ea6576a84c134b704afa715dd46fa97e14e90d91338c07ab7'
assert b'Native 1.1 ' in data[102]
with zipfile.ZipFile(io.BytesIO(data[107])) as z:
    assert z.testzip() is None
    assert set(z.namelist()) == (set(zipfile.ZipFile(io.BytesIO(base[107])).namelist()) | {'build.sh'})
    for n in z.namelist():assert z.read(n)==(P("windows")/n).read_bytes(),n
    assert b'L"1.1",versionBox' in z.read('Window.h')
    assert sha(base[102]).encode() in z.read('BuildResources.py')
setup=P(sys.argv[2]).read_bytes()
assert bytes.fromhex(sha(base[102])) in setup
assert all(bytes.fromhex(sha(data[k])) in setup for k in range(101,110))
assert '1.1'.encode('utf-16le') in setup
print('Windows EXE version, standard/shadow assets, 1.0 upgrade digest and all embedded sources OK.')
pv=P('linux')
with zipfile.ZipFile(sys.argv[3],'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
    for p in sorted(pv.rglob('*')):
        if not p.is_file() or '__pycache__' in p.parts:continue
        z.write(p,'PV/'+p.relative_to(pv).as_posix())
with zipfile.ZipFile(sys.argv[3]) as z:
    assert z.testzip() is None
    assert (z.getinfo('PV/Install.sh').external_attr>>16)&0o111
    assert b'version = "1.1.0"' in z.read('PV/install.py')
    assert len(z.namelist())==23
    for n in ('VI-Bilingual','VI-FontMap'):
        f=n+'_by_k7Ysh5A_41.so'
        assert z.read('PV/'+f)[:5]==b'\x7fELF\x02'
        assert ctypes.CDLL(str((pv/f).resolve())).pengvin_mod_entry
print('PengVIn ZIP, 1.1.0 metadata, source files and both plugin entry points OK.')
