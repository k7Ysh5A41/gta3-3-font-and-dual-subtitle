PengVIn 0.3.0 · ABI 1.4 · Linux x86-64 · 游戏 1.0.2.1
VI 字体与双语 1.1 正式版（非官方移植）。已模拟测试，未在实际游戏中验证。

退出 PengVIn，进入 SteamOS 桌面，先在 Dolphin 打开 Windows10 分区。
解压后在 Install.sh 所在目录右键打开终端，执行
bash Install.sh

需要 Python 3.11 或更高版本和 libcrypto.so.3。源码版请先运行 bash src/build.sh。
脚本读取 PengVIn 配置和 Windows10/PA/VODKA/mods 中已有的资源。
自动定位失败时可以手动指定游戏目录，例如
bash Install.sh "/run/media/$USER/Windows10/PA"
第二个参数可指定 PengVIn 启动器所选的 Mods 绝对路径。
默认使用 ~/.local/share/PengVIn/mods，遵循 XDG_DATA_HOME 和配置中的 title.mods。
不改 Windows 文件，不装 DLL，不修改启动参数和启用状态文件。

在启动器 Mods 页确认 VI-Bilingual 和 VI-FontMap 都已开启，选择正常启动，游戏文本选简体中文。
双语模式、短信和任务名取决于 Windows 已生成的 VIZDB601 表，字体支持1.0 和 1.1 整合包的标准和投影样式。
仅导入已有内容。Windows 更新资源后再次运行安装脚本即可同步。
每个插件目录下的 PengVIn-VI.log 记录最近一次初始化、表挂载与字体匹配情况。
STAGED 表示已提交加载请求。MOUNT 表示文本表已挂载，MATCH 表示命中对应资源。
排查问题时可以在启动器中分别禁用两个插件。移除时退出游戏后删除 Mods 下的
VI-Bilingual_by_k7Ysh5A_41 和 VI-FontMap_by_k7Ysh5A_41 两个文件夹即可。

Source in src/ under GPL-3.0. PengVIn C header from 9293224623de3e6800214d2cdaad20cc475cdb5d.
Ported VI-Bilingual native table mounting, added Linux font support and resource importer.
See src/NOTICE and NOTICE.upstream for prior Windows project credits.
Rebuild with bash src/build.sh using GCC and OpenSSL 3 development headers.
