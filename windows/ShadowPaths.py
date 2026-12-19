import pefile,hashlib,struct,re
from pathlib import Path
raw=Path('shadow/mods/VI-FontMap.dll').read_bytes()
assert hashlib.sha256(raw).hexdigest()=='b16d58eb075e5bc999f01f63b9672f2db9411ad6e837f10fc9062ae6821a040b'
p=pefile.PE(data=raw)
b=bytearray(raw);s=p.sections[1];assert s.Name.rstrip(b'\0')==b'.rdata'
start=s.PointerToRawData+s.Misc_VirtualSize;end=s.PointerToRawData+s.SizeOfRawData
assert not any(b[start:end])
b[end:end]=bytes(512)
for a in p.sections[2:]:
 pos=a.get_field_absolute_offset("PointerToRawData")
 struct.pack_into('<I',b,pos,a.PointerToRawData+512)
struct.pack_into('<I',b,s.get_field_absolute_offset('SizeOfRawData'),s.SizeOfRawData+512)
struct.pack_into('<I',b,p.OPTIONAL_HEADER.get_field_absolute_offset('SizeOfInitializedData'),p.OPTIONAL_HEADER.SizeOfInitializedData+512)
for x in getattr(p,'DIRECTORY_ENTRY_DEBUG',[]):
 if x.struct.PointerToRawData>=end:
  struct.pack_into('<I',b,x.struct.get_field_absolute_offset('PointerToRawData'),x.struct.PointerToRawData+512)
# Relocate the five constant paths within the read-only string table.
for tail in ['.log',r'\styles_catalog.zmt',r'\fonts.off',r'\gfxfontlib_chinese_simplified.gfx',r'\language_sheets.zmt']:
 old=('VI-FontMap'+tail+'\0').encode('utf-16le');new=('VI-FontMap_by_k7Ysh5A_41'+tail+'\0').encode('utf-16le')
 orig=p.get_rva_from_offset(raw.index(old))
 hits=[]
 for m in re.finditer(b'\x48\x8d\x15',raw[:s.PointerToRawData]):
  s0=m.start();pc=p.get_rva_from_offset(s0)+7
  if pc+struct.unpack_from('<i',raw,s0+3)[0]==orig:hits.append((s0,pc))
 assert len(hits)==1
 ref,pc=hits[0];dest=s.VirtualAddress+start-s.PointerToRawData
 struct.pack_into('<i',b,ref+3,dest-pc);b[start:start+len(new)]=new;start+=len(new)
assert start<=end+512 and s.VirtualAddress+start-s.PointerToRawData<=p.sections[2].VirtualAddress
struct.pack_into('<I',b,s.get_field_absolute_offset('Misc_VirtualSize'),start-s.PointerToRawData)
q=pefile.PE(data=bytes(b));q.OPTIONAL_HEADER.CheckSum=q.generate_checksum()
out=Path("build/Shadow_by_k7Ysh5A_41.dll");out.write_bytes(q.write())
q=pefile.PE(str(out));assert q.verify_checksum()
for a,c in zip(p.sections[2:],q.sections[2:]):assert a.get_data()==c.get_data()
print('5 paths; DLL imports, relocation and data verified')
