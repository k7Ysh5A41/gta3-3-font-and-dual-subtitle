import os,sys,tomllib,tempfile,shutil,struct,hashlib,ctypes,subprocess
from pathlib import Path as P
home=P.home()
def xdg(name,default):
    return P(os.getenv("XDG_"+name+"_HOME") or home/default)/"PengVIn"
cfg=xdg("CONFIG",".config")/"config.toml"
conf=tomllib.loads(cfg.read_text()) if cfg.is_file() else {}
target=conf.get("title",{}).get("mods") or xdg("DATA",".local/share")/"mods"
mods=P(sys.argv[2] if len(sys.argv)>2 else target).expanduser()
if not mods.is_absolute():sys.exit("Mods 路径请使用绝对路径，作为第二个参数传入。")
suffix="_by_k7Ysh5A_41"
def child(p,*names):
    if p.is_dir():
        actual={x.name.casefold():x for x in p.iterdir()}
        for n in names:
            if n.casefold() in actual:return actual[n.casefold()]
    return p/names[0]
games=[]
if conf.get("game"):games.append(P(conf["game"]).expanduser())
for path in ("/run/media/*/Windows10/PA","/run/media/Windows10/PA","/media/*/Windows10/PA","/mnt/Windows10/PA"):
    games.extend(P("/").glob(path[1:]))
try:
    games.extend(P(x)/"PA" for x in subprocess.check_output(["findmnt","-rn","-S","LABEL=Windows10","-o","TARGET"],text=True,stderr=subprocess.DEVNULL).splitlines())
except (OSError,subprocess.CalledProcessError):pass
if len(sys.argv)>1:games=[P(sys.argv[1]).expanduser()]
for game in games:
    source=child(child(game,"VODKA"),"mods")
    texts=child(source,"VI-Texts"+suffix,"VI-Texts")
    fonts=child(source,"VI-FontMap"+suffix,"VI-FontMap")
    idx=child(texts,"tables.idx")
    if idx.is_file() and fonts.is_dir():break
else:sys.exit("没有找到完整的 VODKA 双语和字体资源。请先在 Dolphin 打开 Windows10，再运行 bash Install.sh '/实际挂载目录/PA'")
if mods.resolve().is_relative_to(game.resolve()):sys.exit("目标在游戏目录里。请用第二个参数指定 SteamOS 本地 Mods 目录，并在启动器选择它。")
print("从",source,"导入到",mods,flush=True)
if idx.stat().st_size>128<<20:sys.exit("索引过大")
data=idx.read_bytes()
if len(data)<40 or data[:8]!=b'VIZDB601':sys.exit("需要 VIZDB601 格式的 tables.idx")
mode,n=struct.unpack_from("<II",data,8)
if not 0<n<=20000 or len(data)<40+56*n:sys.exit("文本索引损坏")
mods.mkdir(parents=True,exist_ok=True)
with tempfile.TemporaryDirectory(dir=mods,prefix=".VI-import-") as tmp:
    jobs=[]
    for name in ("VI-Bilingual","VI-FontMap"):
        ident=name+suffix
        d=P(tmp)/ident
        dest=mods/ident
        if dest.is_symlink() or (dest.exists() and not (dest/".vi-import").is_file()):sys.exit("存在非本脚本创建的目录，未覆盖 "+str(dest))
        d.mkdir()
        lib=ident+".so"
        shutil.copyfile(lib,d/lib)
        (d/".vi-import").touch()
        (d/"mod.toml").write_text(f'name = "{ident}"\nversion = "1.1.0"\nlibrary = "{lib}"\nenabled = true\nabi = "1.4"\n')
        jobs.append((d,dest))
    b,f=[p[0] for p in jobs]
    t=b/("VI-Texts"+suffix);t.mkdir()
    (t/"tables.idx").write_bytes(data)
    files={x.name.lower():x for x in texts.iterdir()}
    for i in range(n):
        off=40+i*56
        domain=struct.unpack_from("<I",data,off+32)[0]
        stem=data[off+40:off+56].decode("ascii")
        if any(c not in 'abcdefABCDEF0123456789' for c in stem) or domain>2:sys.exit("索引文件名无效")
        file=f"{domain}_{stem}.zldbmt"
        if file.lower() not in files:sys.exit("缺少 "+file)
        shutil.copyfile(files[file.lower()],t/file)
    check=ctypes.CDLL(str(b/(b.name+".so"))).verify_tables
    check.argtypes=[ctypes.c_char_p]
    if not check(os.fsencode(b)):sys.exit("双语表校验失败，原安装不变。")
    print("文本模式",mode,"已验证",n,"张表")
    ctypes.CDLL(str(f/(f.name+".so")))
    for name,valid in {
      'gfxfontlib_chinese_simplified.gfx':['bb94e8e0946448fdcd1636b02382080e351c9cee8f8035d57fa8531720b09efa'],
      'language_sheets.zmt':['49d4b4920a54f24e77c9beb929e44f073f6c466eb38514ac5e3c210aad5c5f21'],
      'styles_catalog.zmt':['20fd6cfe2a3122436a2698b62eb82da2761b23f5853ca423e43e1cfab377e9d4','b191065a2459d48d3908882c8476aceaab172b6bf2a545298d19578bf975e93d']}.items():
        shutil.copyfile(child(fonts,name),f/name)
        with (f/name).open('rb') as fp:digest=hashlib.file_digest(fp,'sha256').hexdigest()
        if digest not in valid:sys.exit("字体资源版本不匹配 "+name)
    print("字幕样式",["标准","投影"][valid.index(digest)])
    done=[]
    try:
        for d,dest in jobs:
            old=P(tmp)/("old-"+d.name)
            if dest.exists():dest.rename(old)
            done.append((d,dest,old))
            d.rename(dest)
    except BaseException:
        for d,dest,old in reversed(done):
            if dest.exists():dest.rename(d)
            if old.exists():old.rename(dest)
        raise
print("1.1 正式版安装完成。请在 PengVIn 的 Mods 中确认两个插件已启用，游戏文本选简体中文。")
