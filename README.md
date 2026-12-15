# Bytecat 0.18.0

Windows 11 桌面工具套件，名字暂定。先验证一个常驻问题：工作时只瞥一眼，就能知道过去一分钟电脑是否忙、内存是否紧张、网络是否在传输。

## 立即试用

旧版 Bytecat 或 Host.exe 正在运行时，请先右键退出旧版。运行下方构建命令后，双击 build\Bytecat-0.18.0.exe。卡片出现在主屏右上角，CPU、RAM 常驻显示。纯核显设备隐藏 VRAM，无可用 GPU 时隐藏 GPU 和 VRAM。默认开启置顶和鼠标透传，卡片不会主动抢焦点。位置由托盘菜单控制，不支持拖拽。首次采样约需一秒，曲线从右侧开始逐渐填满。

| 操作 | 效果 |
|---|---|
| Ctrl + Alt + W 或单击托盘小猫 | 显示或隐藏卡片 |
| Ctrl + Alt + P | 切换鼠标透传，关闭后也可右键卡片 |
| Start with Windows | 登录当前 Windows 账户时自动启动。安装版默认开启，单击可关闭 |
| 右键托盘 → Position、Display | 固定四角，默认跟随主屏右上角。目标屏断开时暂用主屏 |
| Theme | Terminal（默认黑绿）、Midnight（深蓝、冰蓝、淡紫）、Ember（深咖、琥珀、杏橙） |
| Layout | Standard（默认）显示一分钟趋势。Compact 用液位条显示 RAM、三排方格显示 VRAM、分段条显示 CPU 和 GPU。每行可单独勾选 Chart 恢复曲线 |
| Widget Size | 62.5%、75%（默认）、87.5%、100%、125%、150% |
| Screen Margin | 0、8、16（默认）、24、32 DIP。独立于卡片缩放 |
| Background Opacity | 65%、82%（默认）、92%、100% |
| Reset Window Settings | 重置窗口设置，保留像素图标 |
| 再次运行程序 | 在当前配置的位置显示卡片 |

窗口参数随修改保存到 %LOCALAPPDATA%\Bytecat\sprites.ini 的 Window 节。系统缩放和用户缩放各应用一次，基准为 320 × 312 DIP。150% 系统缩放下，默认卡片为 360 × 351 物理像素，默认边距为 24 物理像素。透传开关快捷键和托盘都不可用时，保留卡片右键菜单。

CPU 低于 8% 时小猫休息。8%、20%、45%、75% 分别对应 240、160、110、75 毫秒的帧间隔。GPU 读数显示 0% 时风扇静止。正常模式按负载连续调速，1%、5%、10% 分别为每秒 0.5、2.5、4 帧。75% 以上与动画预览均为每秒 20 帧。RAM 水位跟随真实内存使用率，波纹和气泡按 225 或 150 毫秒更新。右键托盘小猫选择「Preview All Icons (10 s)」可同时预览四项动态图标，数字和曲线仍为真实采样。

Windows 可能将图标放在托盘的隐藏图标列表中。快捷键注册失败时，右键菜单会提示不可用。若托盘和快捷键都不可用，程序会禁止隐藏，避免找不回窗口。

从 0.18.0 起，安装程序会为当前账户添加登录启动项。右键托盘关闭 Start with Windows 后，后续升级和重置窗口设置会保留这个选择。卸载会一并移除启动项。直接运行开发版不会自动添加启动项。若 Windows 已禁用该启动项，可在系统设置的「应用 → 启动」中检查。

四行紧凑布局基准为 272 × 232 DIP，每恢复一项曲线增加 20 DIP。紧凑曲线用两秒内的峰值绘制一列，保留最近一分钟数据。切换主题和布局会记住选择，Reset Window Settings 恢复 Terminal 和 Standard。

下图使用模拟读数展示原生绘制效果。从上至下为 Terminal、Midnight 和 Ember。每排依次为标准布局、紧凑布局、仅保留 CPU 和 GPU 曲线的紧凑布局。

![Bytecat 主题和布局预览](docs/themes.png)

原生版默认使用 Direct2D 软件渲染，传入 --auto 可让系统自动选用设备。运行 Build.cmd Host --test 可做六秒采样和渲染测试，输出 obj/native.bmp。追加 --minute 可测试完整一分钟的采样。旧版 Preview.exe 使用 .NET Framework 和 GDI+，只验证布局与交互。它是独立的实验程序，不进入商店安装包。截图来自原生测试程序的离屏绘制，不包含系统窗口边框。

## 键鼠互动

![方向和拍爪预览](docs/interaction.gif)

右键托盘 → Companion，可分别切换「Follow Mouse Movement」「Tap Paws While Typing」，或播放八秒预览。两项默认开启，仅在显示猫脸时生效。鼠标透传不影响互动。

- 小猫看向最近的移动方向，支持八向。每 75 毫秒比较一次指针坐标，停止约 0.6 秒后视线回正。判断摇晃时还会临时保留水平方向的转折位置。
- 只用 Windows 键盘活动通知触发左右爪交替，不读取按键内容。按下和松开都有可能触发通知，110 毫秒内的连续通知会合并。动画体现节奏，不用于按键计数。
- 隐藏或切换到只看昼夜、留白时暂停互动。近期活动时间只在内存里用于判断节奏，不写入文件或上传。

## 九个特别回应

右键托盘 → Companion → Preview Special Reaction 可以单独预览。Play Special Reactions 默认开启，关闭后仍可预览，原有的日常表情、视线跟随和交替拍爪保留各自的设置。

![内存、显存和媒体播放回应](docs/Overflow-Sing.gif)

- **RAM Overflow** 和 **VRAM Overflow** 在实际占用达到 90% 时触发。小猫先鼓腮，然后喷出水滴或吐出弹跳的像素块，再抬爪擦嘴。每项至少间隔 30 秒，读数必须先降到 85% 以下。两项同时触发时只演占用更高的那项，读数缺失不会重置触发条件。动画不会清理内存或改变监控数值。
- **Sing Along** 在 Windows 媒体会话报告播放时触发。小猫拿起麦克风唱约 5 秒，持续播放时每 30 秒可再唱一次。暂停所有播放器后，在下次采样时收麦。内存提醒优先。可在 Companion → Sing Along with Media 单独关闭。
- 每秒只检查一次 [Windows 系统媒体会话](https://learn.microsoft.com/en-us/uwp/api/windows.media.control.globalsystemmediatransportcontrolssessionmanager) 的播放状态，不录音、不读取曲目信息、不控制播放器。歌曲和视频都能触发。未接入系统媒体控制的播放器无法触发。音符按预设节奏变化，动画不发声。

![日常互动预览](docs/Companion-Reactions.gif)

| 菜单名称 | 触发方式 | 最短间隔 |
| --- | --- | --- |
| Fast Paws | 2 秒内累计 12 次合并后的键盘活动，双爪飞快敲击 | 20 秒 |
| Big Stretch | 密集输入结束后停打 8 秒，伸爪露出肉垫 | 2 分钟 |
| Seeing Stars | 水平移动后，1.5 秒内反向 4 次，每段至少 26 像素 | 45 秒 |
| Midnight Yawn | 本地时间 23 点至次日 5 点，已活跃 20 分钟 | 1 小时 |
| Coffee for You | 累计活跃 50 分钟后，等你停手至少 3 秒再递咖啡 | 90 分钟 |
| Welcome Back | 离开至少 10 分钟再回来，小猫探头挥两次爪 | 每次回来一次 |

表格前两项依赖 Tap Paws While Typing，第三项依赖 Follow Mouse Movement。其余三项根据系统闲置时长和本地时间判断。闲置满一分钟暂停累计活跃时间，满三分钟或隐藏猫咪时清零。手动预览暂停计时，不消耗冷却时间。可打开[六种日常互动的离线原型](docs/Companion-Studio.html)对照动画。

## Companion

![小猫的一天](docs/companion.gif)

右键托盘小猫 → Companion → A Day with Bytecat (16 s)，每两秒展示一种表情，结束后回到之前选择的模式。可选猫咪和昼夜、只看猫咪、只看昼夜、留白。日常状态下，小猫会偶尔眨眼、动耳朵，不发声音或弹通知。

![八个表情](docs/moods.png)

- 启动时爱心眼持续两秒。三分钟没有键鼠操作后再回来，爱心眼持续四秒。程序只查询 Windows 的输入闲置时长，不记录按键内容。
- CPU 与 GPU 中较高的一项连续两次达到 15% 时好奇，连续三次达到 40% 时专注，连续三次达到 85% 时冒汗。内存达到 92% 或显存达到 96% 持续八次也会冒汗。冒汗仅表示资源繁忙，不是温度报警。负载回落至 25% 以下、内存压力解除，连续三次后短暂微笑。
- 轻负载下，一分钟没操作开始犯困，夜间缩短为十五秒。三分钟没有操作就打盹。表情有短暂的停留时间，避免随采样闪烁。
- 昼夜按本机时钟变化。05–08 时为清晨，08–17 时为白天，17–20 时为傍晚，其余时间为夜晚。没有联网或定位，图标不代表实时天气。

## 独立像素图标

右键卡片或托盘 → Pixel Icons → CPU、RAM、GPU、VRAM。每栏可以选择奔跑猫、液位槽、风扇、信号柱、像素矩阵、显存堆栈、自定义 .pixel 或关闭图标。选择保存在 %LOCALAPPDATA%\Bytecat\sprites.ini。托盘猫仍跟随 CPU。

用记事本编辑程序旁的 CPU.pixel、RAM.pixel 、GPU.pixel，也可自行创建 VRAM.pixel。每个文件 16 行，每行 16 个字符，保存为 ASCII 或无 BOM 的 UTF-8。点号留空，# 使用指标色，+ 使用灰绿，X 使用亮白，* 随负载从底向上点亮。重新打开右键菜单，选择自定义即可加载。文件缺失或格式错误时自动回到对应的默认图标。

GPU 百分比取 Windows GPU Engine 计数器。按适配器和物理引擎汇总进程后取最高值。没有有效数据时显示 -- 并留出图表空缺。不能从这个数值判断独显型号、温度或显存占用。

## VRAM 显存堆栈

VRAM 按 DXCore 报告的专用显存容量选取容量最大的独立显卡，用其 LUID 匹配 Windows GPU Adapter Memory 的 Dedicated Usage 计数器。GPU 行沿用跨显卡最繁忙引擎，两个数据可能来自不同的显卡。Windows 和厂商工具的内存统计口径可能不同。

VRAM 默认图标 Memory Stack 由三层等距菱形组成，从下往上填充，共 24 格。旧的 6 × 6 Pixel Matrix 仍可选。升级时保留手动选择的图标。中间每根柱子显示两秒内的最大占用，合计 60 秒。右键托盘预览图标时，读数和柱状图保留真实采样。

## 构建

在项目目录的 PowerShell 中运行。原生目标需要MSVC x64 和 Windows 11 SDK，脚本自动查找 Build Tools。

```powershell
.\Build.cmd Host
.\Build.cmd Host --test
.\build\Bytecat-0.18.0.exe
```

运行 .\Build.cmd Host --test --startup 可在当前账户的临时注册表键中验证开关和路径冲突处理。此测试不会改动实际登录启动项。

在项目根目录运行 .\Package.cmd 可生成当前用户安装包 dist\Bytecat-Setup-0.18.0-x64.exe。安装 MSVC ARM64 工具链后，运行 .\Package.cmd arm64 生成 ARM64 安装包。两个架构共用中间目录，请依次构建。默认像素素材来自 assets 目录。

预览目标使用系统的 .NET Framework 4.x 编译器。加 --test 会隐藏运行约一分钟，检查有效样本数和内存值，输出 build/test.txt 与 build/preview.png。

```powershell
.\Build.cmd Preview --test
```

## 交付状态

| 组件 | 当前范围 | 验证状态 |
|---|---|---|
| preview/Preview.cs | 一秒采样，60 点曲线，拖动、置顶、退出 | 已编译，通过 60 秒离屏采样，交互待人工体验 |
| host/Main.cpp | Win32 窗口、Direct2D DC 渲染目标与逐像素透明窗口、点阵绘制、DPI 变更、窗口菜单 | x64 编译、窗口启停和离屏绘制已验证 |
| host/Sampler.h | GetSystemTimes、GlobalMemoryStatusEx、GetIfTable2 | 六次采样通过，精度待对照 |
| host/Tray.h | 托盘、右键菜单、全局快捷键、Explorer 重启后恢复 | 隔离桌面验证了热键注册和消息处理，真实系统托盘待验证 |
| Settings、MSIX | 仅设计 | 未实施 |

查看 [产品与技术计划](PLAN.md) 和 [验收清单](tests/Acceptance.md)。
