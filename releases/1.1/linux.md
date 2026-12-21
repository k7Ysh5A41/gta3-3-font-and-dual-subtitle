**1.1 正式版**　两个插件的清单版本更新为 1.1.0，兼容 Windows 1.0 和 1.1 生成的资源。

适用于 Linux x86-64、SteamOS、PengVIn 0.3.0（ABI 1.4）与单机版 1.0.2.1。

如已用 Windows 1.0 生成完整资源，可直接复用。首次安装时，**请先用 [Windows VODKA 安装器](https://github.com/k7Ysh5A41/gta3-3-font-and-dual-subtitle/releases/tag/vodka-v1.1) 生成字体与双语资源。** 此 ZIP 含两个预编译的 .so 插件、安装脚本和源码，依赖 Python 3.11+ 和 libcrypto.so.3。

1. 退出 PengVIn，在桌面模式挂载包含 PA/VODKA/mods 的分区。
2. 下载下方带有 PengVIn 前缀的 ZIP，解压并进入 PV 文件夹，执行 `bash Install.sh`。如需指定目录，执行 `bash Install.sh "/实际路径/PA"`。
3. 在启动器中启用 VI-Bilingual 和 VI-FontMap，游戏文本选择简体中文。

在 Windows 更新字体、字幕、短信或任务名称后，再执行一次导入即可。Linux 安装器只读取 Windows 资源。
