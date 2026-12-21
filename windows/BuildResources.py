import hashlib,pathlib,zipfile
P=pathlib.Path
names=['vicerpf.exe','VI-Bilingual_by_k7Ysh5A_41.dll','VI-FontMap_by_k7Ysh5A_41.dll','gfxfontlib_chinese_simplified.gfx','language_sheets.zmt','styles_catalog.zmt','source.zip','Shadow_by_k7Ysh5A_41.dll','styles_shadow.zmt']
with zipfile.ZipFile('assets/source.zip','w',compression=zipfile.ZIP_DEFLATED)as z:
 for p in sorted(P('.').iterdir()):
  if p.is_file() and p.name!='resources.h' and p.suffix not in ['.exe','.res','.o','.obj','.lib','.dll']:z.write(p)
 for p in sorted(P('licenses').glob('*')):z.write(p)
def form(h):return '{'+','.join(str(i)for i in h)+'}'
items=[form(hashlib.sha256((P('assets')/n).read_bytes()).digest())for n in names]
P('resources.h').write_text('static const unsigned char oldFont[32]='+form(bytes.fromhex('d562f5304d163398489366693d1582f1fc95af0111b4e5e6fd31d7355aa678a3'))+',oldText[32]='+form(bytes.fromhex('e36ff4f191059a3e03de63254f7f2da463f9b9bafdb249b293babd6d80ddbef1'))+',oldShadow[32]='+form(bytes.fromhex('b16d58eb075e5bc999f01f63b9672f2db9411ad6e837f10fc9062ae6821a040b'))+',hashes[9][32]={'+','.join(items)+'};\n')

# The author-suffixed text DLL shipped with the 1.0 installer.
with P("resources.h").open("a") as out:
 print("static const unsigned char textV10[32]="+form(bytes.fromhex("0496bf49c9c9912214a38663bc24370ca1c2d7eeac102ebb4402b3c1b5ed696a"))+";",file=out)

prior=[form(bytes.fromhex(h)) for h in P('FontReleases.txt').read_text().split() if len(h)==64]
with P("resources.h").open("a") as out:
 print("static const unsigned char fontReleases[][32]={"+",".join(prior)+"};",file=out)
