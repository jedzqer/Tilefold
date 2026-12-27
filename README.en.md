# Tilefold

[简体中文](README.md) · English · [Releases](https://github.com/jedzqer/Tilefold/releases)

**Bring phone-style folders to your Windows 11 desktop.** Group shortcuts by task and launch any visible app with one click. Dragging an icon between groups leaves the file where it is.

[Portable ZIP](https://github.com/jedzqer/Tilefold/releases/download/v1.0.3/Tilefold-1.0.3-windows-x64.zip) · [MSI installer](https://github.com/jedzqer/Tilefold/releases/download/v1.0.3/Tilefold-1.0.3-windows-x64.msi) · Windows 11 x64 · 1.0.3 · [MIT](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md)

![Desktop captures of three Tilefold groups in two sizes](docs/media/folders.png) ![Scrolling through the developer tools folder and moving away to return to the first row](docs/media/scroll.gif)

Scroll over a folder to browse more icons. Click **更多** (More) to see the full group. Right-click a folder to change its width and height from one to six cells.

## Give each screen a role

Keep creative tools on your main display and music on the other. Drag a folder by its title to move it between screens. Disconnect a display and its groups temporarily move to the main screen. Reconnect it to restore their positions.

Tilefold places new groups near the pointer and looks for space on other displays when the main grid fills up. Mixed scaling and hot-plugging still need hardware testing.

## Try it

1. Extract the ZIP to a writable folder and run `Tilefold.exe`, or install the MSI and open Tilefold from Start.
2. Right-click an empty area on the desktop and choose **新建收纳文件夹** (New folder group). Drag shortcuts into it. Drag its title to snap the group to the grid.
3. Double-click the tray icon for settings. Select **GitHub 查看更新** to view the latest release. To quit, right-click the tray icon and select **退出** (Exit).

Tilefold hides the native desktop icon layer while running. Explorer and the taskbar stay active. Exiting normally makes native icons visible again, even if you had previously hidden them.

## Keep your layout

Back up the portable app’s `data` folder before replacing it. The installed version stores its data in `%LOCALAPPDATA%\Tilefold\data`.

## Build and test

Use Visual Studio 2022 with MSVC v143, Windows SDK 10.0.26100 or later and CMake 3.20 or later.

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

See the [Chinese technical guide](https://github.com/jedzqer/Tilefold/blob/HEAD/DEVELOPMENT.md) for packaging, configuration and limitations. [Report an issue](https://github.com/jedzqer/Tilefold/issues) with your Windows build, display scaling and steps to reproduce.
