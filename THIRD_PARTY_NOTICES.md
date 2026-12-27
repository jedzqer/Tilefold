# Tilefold 第三方组件与资源说明

Tilefold 项目代码采用 [MIT 许可证](LICENSE)。以下组件、字体和第三方标识的权利归各自权利人所有。

## 随程序分发

- **Microsoft Visual C++ 运行库**。Release 构建将 MSVC 运行库静态链接到 Tilefold.exe。分发时请遵守所用 Visual Studio 版本的许可条款，参见 [Microsoft 的 C++ 文件再分发说明](https://learn.microsoft.com/cpp/windows/redistributing-visual-cpp-files)。
- **文档图片**。便携包和安装包包含 `docs/media/folders.png` 与 `docs/media/scroll.gif`。图中展示的第三方应用图标、名称与商标用于演示桌面布局，相关权利归各自权利人所有。

## 由 Windows 提供

- **系统组件**。窗口、桌面、图形及图像处理使用 Win32、Shell、COM、GDI、DWM、Direct3D 11、DXGI、Direct2D、DirectComposition、DirectWrite 和 Windows Imaging Component 等系统接口。安装包不附带这些系统 DLL。
- **字体与图标**。程序请求系统字体 Microsoft YaHei UI，并从本机应用、快捷方式与 Windows Shell 读取图标。安装包不包含该字体文件或用户的快捷方式。

## 构建与打包工具

构建使用 MSVC、Windows SDK 和 [CMake / CPack](https://cmake.org/licensing/)，生成 MSI 时还使用 [WiX Toolset 3](https://github.com/wixtoolset/wix3)。用户运行 Tilefold 无需安装这些工具。
