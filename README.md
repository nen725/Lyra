# Lyra 知音栏

**Windows 11 x64 · v1.3 · C++ / Win32**　[English](#english)

Lyra 在主屏幕任务栏显示当前播放的媒体信息，支持按应用优先级自动切换、播放控制和同步歌词。程序以独立窗口运行，无需安装，界面语言为简体中文。

![迷你、常规和完整模式的模拟曲目预览](docs/Lyra-preview.png)

## 快速开始

1. 下载 [Lyra.exe](Lyra.exe)，放入具有写入权限的独立文件夹。此版本未进行代码签名。也可以按下文说明自行编译。
2. 双击启动，打开播放器并播放媒体。右键单击组件或系统托盘图标，选择“打开设置”。
3. 升级前请从托盘退出旧版。替换可执行文件，保留同目录中的 Lyra.ini 和 Lyrics 文件夹。1.3 首次运行默认使用应用优先顺序。

## 显示和操作

| 操作 | 功能 |
| --- | --- |
| 单击文字 | 依次切换迷你、常规和完整模式。鼠标悬停不会改变布局。 |
| 单击封面 / 单击鼠标中键 | 播放或暂停 / 下一首。具体可用性由播放器决定。 |
| 常规和完整模式 | 固定显示上一首、播放或暂停、下一首。完整模式提供更宽的文字区域。 |
| 迷你模式 | 保留封面、文字和进度条。空间不足时优先显示歌手。 |
| 单击托盘图标 | 临时隐藏或恢复组件。手动隐藏后需要手动恢复。 |
| 右键菜单 | 选择播放来源、调整位置、设置全屏隐藏或退出程序。 |

在“外观”和“字体与信息”中可调整背景透明度、圆角、描边、强调色、深浅主题、动画速度、字体、字号、封面、专辑和进度条。背景透出任务栏原有的视觉效果。“布局与操作”支持左右对齐、调整间距和额外宽度。组件不预留任务栏空间，图标较多时可能需要手动调整位置。

![外观设置](docs/Settings0.png)

## 应用优先级与空闲状态

“优先顺序”提供置顶、上移和下移操作。正在播放的应用优先于已暂停的应用。同时播放时，默认顺序为 Apple Music、网易云音乐、抖音、哔哩哔哩、浏览器、其他应用。调整排序只会改变显示与控制目标，不会暂停其他应用。“音源与歌词”也支持跟随 Windows 或指定来源。

![播放优先顺序](docs/Settings4.png)

在“布局与操作 → 无播放时”中选择隐藏、迷你 CD 或保留布局。系统报告暂停或停止约 1.8 秒后进入空闲状态，恢复播放时还原原有模式和宽度。音量辅助识别另有静音缓冲时间。

![空闲状态的浅色与深色效果](docs/Lyra-idle.png)

## 播放器兼容性与隐私

- 歌名、歌手、专辑、封面、进度和播放控制依赖 Windows 系统媒体会话。缺少时间轴时，进度和歌词同步可能不可用。网页通常按浏览器识别，无法可靠区分不同站点。
- “应用音量辅助识别”默认开启，可在“音源与歌词”中关闭。必要时读取默认输出设备的音频会话、进程名称和音量峰值，不录音。网易云音乐、抖音和哔哩哔哩客户端仅通过音量识别时，只显示应用名和播放状态。识别受进程名称、设备和客户端版本影响。
- 本地歌词优先。在 Lyrics 文件夹放入 UTF-8 同步 LRC 文件，命名为“歌手 - 歌名.lrc”或“歌名.lrc”，然后选择“重新加载歌词”。支持多时间标签和时间偏移。无匹配时显示歌曲信息。
- 在线歌词默认关闭。启用后，显示歌词且本地未匹配时，程序会向 [LRCLIB](https://lrclib.net/) 发送歌名、歌手及可用的专辑和时长。已识别的抖音、哔哩哔哩、浏览器及仅靠音量识别的来源跳过联网匹配。
- 设置保存在程序目录的 Lyra.ini 中。退出后删除该文件即可重置。卸载前请备份个人歌词，再删除程序文件夹。

<details><summary>更多界面 / Additional screenshots</summary>

![字体与信息 / Typography](docs/Settings1.png)
![布局与操作 / Layout](docs/Settings2.png)
![音源与歌词 / Sources and lyrics](docs/Settings3.png)

</details>

## 资源占用

Windows 任务管理器的一次运行截图显示，Lyra.exe 内存为 **8.8 MB**，CPU 为 **0.1%**，磁盘为 0 MB/s，网络为 0 Mbps。截图未记录播放状态、采样时长或构建编号。以上为单次观察值，不能用于推断平均值或峰值。封面解码、界面缩放、歌词查询及打开设置窗口均可能影响占用。

## 编译与测试

安装 Visual Studio 2022 的 C++ 桌面开发工具及 Windows 11 SDK，在 x64 开发者命令提示符中运行以下命令。保留全部 .inl 文件。

~~~bat
cd Source
build.cmd
Lyra.exe --test
Lyra.exe --ui-check
~~~

--test 生成模拟界面预览并检查排序、歌词和布局。--ui-check 使用隐藏窗口测试设置读写、布局切换和缩放。真实播放器兼容性需另行验证。

---

## English

Lyra is a portable media widget for the primary Windows 11 x64 taskbar. It displays track metadata, selects active applications by priority, controls playback and displays synchronized lyrics. The interface is in Simplified Chinese. The screenshots above use simulated media data.

### Getting started

1. Download [Lyra.exe](Lyra.exe) to a writable folder. The binary is unsigned. You can also build it from source.
2. Run Lyra and start playback. Right-click the widget or tray icon and select **打开设置** to open Settings.
3. To upgrade, exit the previous version from the tray, replace the executable and retain Lyra.ini and the Lyrics folder. Version 1.3 starts in priority mode on first use.

### Controls and appearance

| Action or mode | Behavior |
| --- | --- |
| Click the text | Cycle through Mini, Standard and Full. Hovering does not resize the widget. |
| Click the artwork / middle-click | Toggle playback / skip to the next track, when supported. |
| Standard and Full | Fixed previous, play/pause and next buttons. Full provides more space for text. |
| Mini | Artwork, text and progress. The artist takes precedence over the album when space is limited. |
| Click the tray icon | Manually hide or restore the widget. Manual hiding persists until you restore it. |
| Right-click | Select a source, adjust positioning, toggle full-screen hiding or exit. |

Appearance and Typography control opacity, corner radius, outline, accent color, theme, animation speed, font, size, artwork, album and progress style. The translucent surface reveals the underlying taskbar. Layout controls alignment, offset and extra width. The widget reserves no taskbar space. Adjust its position if it overlaps other icons.

### Source selection and idle behavior

Under **优先顺序** (Priority), move a group to the top, up or down. Playing apps take precedence over paused apps. The default order for simultaneous playback is Apple Music, NetEase Cloud Music, Douyin, Bilibili, browsers and other apps. Reordering changes the display and control target without pausing other apps. Under **音源与歌词** (Sources and Lyrics), you can also follow Windows or select a specific source.

Under **布局与操作 → 无播放时** (Layout → When idle), choose Hide, Mini CD or Keep layout. After about 1.8 seconds of reported inactivity, Lyra enters the selected state. Playback restores the previous mode and width. Audio-level detection adds a silence buffer.

### Compatibility and privacy

- Metadata, artwork, playback position and controls depend on Windows media sessions. Missing timeline information can affect progress and lyrics. Web players are usually grouped by browser and individual sites cannot be reliably distinguished.
- Optional audio-level detection is enabled by default. Disable it in Sources and Lyrics. When needed, Lyra checks default output sessions, process names and peak levels without recording audio. For NetEase Cloud Music, Douyin and Bilibili desktop clients detected only by level, it displays the app name and activity status. Detection depends on device, executable name and client version.
- Place UTF-8 synchronized LRC files in Lyrics as Artist - Title.lrc or Title.lrc and reload lyrics. Multiple timestamps and offsets are supported. Missing lyrics fall back to track information.
- Online lookup is off by default. When enabled, if lyrics are displayed and no local match exists, Lyra sends title, artist and available album and duration information to [LRCLIB](https://lrclib.net/). Recognized Douyin, Bilibili, browser and level-only sources skip online lookup.
- Settings are stored in Lyra.ini beside the executable. Exit and delete the file to reset preferences. To uninstall, back up personal lyrics and remove the application folder.

### Resource usage

One Windows Task Manager snapshot showed **8.8 MB of memory**, **0.1% CPU**, 0 MB/s disk activity and 0 Mbps network activity for Lyra.exe. The playback state, sampling duration and exact build were not recorded. This single observation does not establish an average or peak. Artwork decoding, display scaling, online lyrics and the settings window may affect resource use.

### Build and verification

Install the Visual Studio 2022 Desktop development with C++ workload and the Windows 11 SDK. Keep all .inl files. Run the commands in the build section above in an x64 Developer Command Prompt. The --test option generates simulated previews and checks priority, lyrics and layout. The --ui-check option uses hidden windows to verify settings persistence, mode transitions and scaling. Test real media clients separately.
