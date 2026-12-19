import pefile,sys,pathlib
p=pefile.PE(sys.argv[1])
d=pathlib.Path("assets");d.mkdir(exist_ok=True)
r=next(x for x in p.DIRECTORY_ENTRY_RESOURCE.entries if x.id==10)
for ent in r.directory.entries:
 b=ent.directory.entries[0].data.struct
 path=d/['vicerpf.exe','VI-Bilingual_by_k7Ysh5A_41.dll','VI-FontMap_by_k7Ysh5A_41.dll','gfxfontlib_chinese_simplified.gfx','language_sheets.zmt','styles_catalog.zmt','source.zip','Shadow_by_k7Ysh5A_41.dll','styles_shadow.zmt'][ent.id-101]
 with open(path,"xb")as f:f.write(p.get_data(b.OffsetToData,b.Size))
