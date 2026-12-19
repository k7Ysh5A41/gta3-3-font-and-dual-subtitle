"""Pair a newly rebuilt Full font library with both VI-FontMap variants.
Run from the installer source directory. Input templates stay immutable."""
from pathlib import Path
from hashlib import sha256
import sys,struct,pefile
templates={
 'VI-FontMap_by_k7Ysh5A_41.dll':('a05874a425d056943e2e3c2430ee906bb586c4766f5784d61e90eceff1fba9e6','styles_catalog.zmt'),
 'Shadow_by_k7Ysh5A_41.dll':('dc8079005bc9912b5331233ddc6b66a26aa7fd7e8ed9fe95c42cda7a43ed20ca','styles_shadow.zmt')}
old=bytes.fromhex('37f4d0d8f83e9189710476070b6882fd96d93333209633c84c030be0de0b48e1')
oldsize=struct.pack('<I',81241839)
root=Path(sys.argv[1]);assets=Path('assets');name='gfxfontlib_chinese_simplified.gfx'
gfx=(root/'final'/name).read_bytes()
assert gfx[:4]==b'GFX*' and len(gfx)==struct.unpack_from('<I',gfx,4)[0]
new=sha256(gfx).digest();size=struct.pack('<I',len(gfx))
def sha(path):return sha256(path.read_bytes()).hexdigest()
history=Path('FontReleases.txt')
known=set(history.read_text().split()) if history.exists() else set()
outputs={}
for file,(expected,style) in templates.items():
 base=root/'templates'/file
 assert sha(base)==expected
 buf=base.read_bytes()
 assert buf.count(old)==1 and buf.count(oldsize)==3
 assert sha256((assets/style).read_bytes()).digest() in buf
 v=pefile.PE(data=buf.replace(old,new).replace(oldsize,size))
 v.OPTIONAL_HEADER.CheckSum=v.generate_checksum()
 output=v.write()
 assert pefile.PE(data=output).verify_checksum()
 assert output.count(new)==1 and output.count(size)==3
 outputs[file]=output
 known.add(expected)
 known.add(sha256(output).hexdigest())
for file in outputs:assert sha(assets/file) in known
for file,data in outputs.items():(assets/file).write_bytes(data)
(assets/name).write_bytes(gfx)
history.write_text(''.join(x+chr(10)for x in sorted(known)))
print('Both Full plugin asset manifests updated',len(gfx),new.hex())
