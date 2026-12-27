# Tilefold

简体中文 · [English](README.en.md) · [版本记录](https://github.com/jedzqer/Tilefold/releases)

**把手机上的大文件夹带到 Windows 11。常用应用，一点就开。**

把编辑器、终端和浏览器收进「开发」，把播放器和游戏放进「下班」。常用图标直接点，偶尔用的滚一滚就能找到。随时拖动图标重新分组，文件始终留在原处。

[下载便携版 ZIP](https://github.com/jedzqer/Tilefold/releases/download/v1.0.3/Tilefold-1.0.3-windows-x64.zip) · [下载安装版 MSI](https://github.com/jedzqer/Tilefold/releases/download/v1.0.3/Tilefold-1.0.3-windows-x64.msi) · Windows 11 x64 · 1.0.3 · [MIT](LICENSE) · [第三方组件与资源说明](THIRD_PARTY_NOTICES.md)

![三种桌面收纳文件夹的实际效果](docs/media/folders.png)

## 给桌面留点空白

- **一格放下更多应用**　点击「更多」展开整个分组，也可以在分组上滚动翻页。
- **每块屏幕各有分工**　主屏放创作工具，副屏放聊天和音乐。拖动标题就能跨屏移动，松手自动对齐。拔掉副屏后分组会临时回到主屏，接回时恢复原位。
- **让壁纸透出来**　右键分组调整行列数，在设置里调节背景透明度和圆角。

![滚轮浏览分组，鼠标移开后回到第一行](docs/media/scroll.gif)

## 三步上手

1. **启动**　将 ZIP 完整解压到可写目录，双击 `Tilefold.exe`。使用 MSI 安装后，从开始菜单打开。
2. **建组**　在桌面空白处右键选择「新建收纳文件夹」，输入名称。也可以直接按下鼠标中键。
3. **拖入图标**　把桌面上的快捷方式拖进分组，单击图标就能启动。想单独摆放时，直接拖回桌面。

双击托盘图标打开设置，可开启登录时自动启动，点击「GitHub 查看更新」可查看最新正式版。右键托盘图标选择「退出」即可回到系统桌面。

> Tilefold 运行时会隐藏系统桌面图标。正常退出后会重新显示它们，即使你原先选择了隐藏。

## 使用提示

- **多屏**　新分组优先在鼠标所在屏幕创建。主屏放不下新图标时，会继续在其他屏幕找空位。所有屏幕都放满时，图标可能重叠。
- **备份**　更新便携版前，请备份程序目录里的 `data` 文件夹。安装版数据保存在 `%LOCALAPPDATA%\Tilefold\data`。
- **已知限制**　暂不支持从资源管理器将文件直接拖入收纳分组。可以先把文件拖到桌面空白处，再将图标拖入分组。部分第三方右键子菜单可能为空。不同缩放比例的多屏组合和热插拔仍需实机验证。

[开发指南](https://github.com/jedzqer/Tilefold/blob/HEAD/DEVELOPMENT.md) · [反馈问题](https://github.com/jedzqer/Tilefold/issues) · [MIT 许可证](LICENSE)
