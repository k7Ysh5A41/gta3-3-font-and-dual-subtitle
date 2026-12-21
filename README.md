# VI 字体与双语 1.1 正式版 · by_k7Ysh5A_41

单机版 1.0.2.1。支持简体字幕加英文、繁体转简体加英文、繁体转简体单行。短信和任务名称可在生成索引时单独选模式。使用简体中文游戏界面。请根据使用平台下载对应安装包。

| 平台 | 发行版 | 安装方法 |
| --- | --- | --- |
| Windows x64 | [VODKA 1.1](https://github.com/k7Ysh5A41/gta3-3-font-and-dual-subtitle/releases/tag/vodka-v1.1) | 退出游戏，运行附件中的 EXE，选择字体与文本模式。 |
| Linux / SteamOS x86-64 | [PengVIn 1.1](https://github.com/k7Ysh5A41/gta3-3-font-and-dual-subtitle/releases/tag/pengvin-v1.1) | 先用 Windows 安装器生成资源，解压附件中的 PengVIn ZIP，进入 PV 目录执行 `bash Install.sh`。 |

两个发行版均适用于单机。请下载带平台名称的附件。GitHub 自动生成的 Source code 是源码。下载后可对照 [1.1 发行文件的 SHA-256](releases/1.1/SHA256SUMS) 校验文件。

### 从 1.0 升级

1.1 沿用 1.0 的字体资源和文本索引格式。Windows 安装器可识别 1.0 正式版双语插件。退出游戏后，按原有选择运行 1.1 安装器即可。若仅更新 PengVIn 插件，可直接用现有 1.0 资源重新运行 Linux 安装脚本。

历史版本：[VODKA 1.0](https://github.com/k7Ysh5A41/gta3-3-font-and-dual-subtitle/releases/tag/vodka-v1.0) · [PengVIn 1.0](https://github.com/k7Ysh5A41/gta3-3-font-and-dual-subtitle/releases/tag/pengvin-v1.0) · [1.0 校验值](releases/1.0/SHA256SUMS)。

### 编译 Windows 图形安装器

在 `windows` 中按 [BUILD.txt](windows/BUILD.txt) 操作。使用 `Extract.py` 可从上面的 Windows 发行版提取构建所需的资源。需要重新编译时，请在独立目录中操作，避免覆盖现有资源。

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
