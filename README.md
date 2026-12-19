# VI 字体与双语 · by_k7Ysh5A_41

单机版 1.0.2.1。支持简体字幕加英文、繁体转简体加英文、繁体转简体单行。短信和任务名称可在生成索引时单独选模式。使用简体中文游戏界面。仓库仅提供源码，无游戏文件、字体、生成表或第三方 DLL。

## Windows x64 / VODKA

使用 Zig 0.14.1 和 Bash，在根目录执行 `bash windows/build.sh`。将 windows/out/VI-Bilingual_by_k7Ysh5A_41.dll 放入 VODKA/mods。索引路径为 VODKA/mods/VI-Texts_by_k7Ysh5A_41/tables.idx。

从自己的简中、繁中、英文文本输入生成索引。先创建输出目录 OUT，在 Windows 运行：

```text
Generator.exe SUB SC TW EN OUT [CONVERSATIONS|-] [cellphone_texts.zmt|-] [SMS] [MISSION]
```

SUB、SMS、MISSION 的 0 表示关闭，1 至 3 对应上述三种模式。启用短信时提供手机源文件。示例使用模式 2 字幕和任务名称，关闭短信：

```text
Generator.exe 2 SC TW EN OUT - - 0 2
```

### 字体

Windows 字体基于已有的 VI-FontMap 及 Shadow 模板。此处提供字体生成和模板更新代码，原版模板 DLL 源码未包含。需要自行准备有权使用的素材。

1. 在 Linux 或 WSL 安装 Python 3、fonttools 和 pefile。进入 windows/font-base，按 base.sha256 放入两个原始 GFX，在 fonts 目录放入 11 个对应的合并 TTF，文件名格式为两位编号、下划线和内部字体名。
2. 执行 `python3 rebuild.py fonts final`。将原始两个模板置于 templates 目录。回到 windows 目录，在 assets 中准备已知版本的两个 DLL 和 styles_catalog.zmt、styles_shadow.zmt。文件名及校验值见 UpdateFont.py。先备份 assets。
3. 运行 `python3 UpdateFont.py font-base` 更新本地输出。标准版使用 VI-FontMap_by_k7Ysh5A_41.dll 和 styles_catalog.zmt，投影版使用 Shadow_by_k7Ysh5A_41.dll 和改名为 styles_catalog.zmt 的 styles_shadow.zmt。只部署一套。DLL 放在 VODKA/mods，资源放在 VI-FontMap_by_k7Ysh5A_41 子目录，包括同版的 language_sheets.zmt 和 gfxfontlib_chinese_simplified.gfx。

## Linux x86-64 / PengVIn 0.3.0

安装 GCC、OpenSSL 3 开发包和 Python 3.11+。在根目录执行 `bash linux/src/build.sh`，再执行 `bash linux/Install.sh /path/to/PA`。安装器导入上面 Windows 目录中的已生成资源。Linux 字体插件从 C 源码构建，校验指定 Full 版资源，换字库后需要同步核对 font.c 中的大小与校验值。详见 [安装说明](linux/README.txt)。

许可与来源见 LICENSE、各目录 NOTICE 和 windows/licenses。
