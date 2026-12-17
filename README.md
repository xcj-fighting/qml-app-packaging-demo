# qml-app-packaging-demo

本项目用于学习和记录 Qt Quick（QML）应用的构建、部署与打包流程。通过一个带计数按钮的窗口，演示如何收集运行库、插件和 QML 模块，生成 Windows ZIP 和 Linux DEB，并验证程序能否在未安装 Qt 开发环境的电脑上运行。

## 两种打包方法

| 方法 | 适用场景 | 执行流程 | 产物 |
| --- | --- | --- | --- |
| 手动运行 `windeployqt` | Windows 上首次学习部署，想看清楚需要哪些文件 | 编译 Release → 复制 EXE → 扫描 QML 并收集依赖 | 可整体复制或压缩的目录 |
| 使用 CMake `install()` 和 Qt 部署脚本 | 希望在 Windows 和 Linux 上复用安装规则 | 编译 Release → 安装程序并部署依赖 → 按需使用 CPack 打包 | 可运行的目录、Windows ZIP 或 Linux DEB |

第一次学习时，建议在 Windows 上依次尝试两种方法，对照生成的目录。两种方法可以独立使用。如果只想生成 ZIP 或 DEB，按第一节配置项目后即可执行第四节的打包命令。

## 一、编译 Release 版本

以下命令都从项目根目录执行。项目使用 C++17、CMake 3.19 及以上版本、Qt 6.5 及以上版本，需要 Qt Quick 和 Qt Quick Controls。示例使用 Ninja 和动态链接的 Qt，各平台分别构建，安装路径按本机环境调整。

[main.cpp](main.cpp) 通过 `engine.loadFromModule("PackagingDemo", "Main")` 加载 [Main.qml](Main.qml)。[CMakeLists.txt](CMakeLists.txt) 中的 `qt_add_qml_module()` 将它嵌入可执行文件。发布时无需单独复制这个 `Main.qml`，但它导入的 `QtQuick` 和 `QtQuick.Controls` 仍需要对应的运行库和插件。

### Windows · PowerShell

示例使用 Qt 6.6.1 和 MinGW 11.2.0。确保 `cmake` 和 `ninja` 已加入 `PATH`，并在同一个 PowerShell 窗口中执行后续命令。

```powershell
$qt = "D:/Qt6.6.1/6.6.1/mingw_64"
$mingw = "D:/Qt6.6.1/Tools/mingw1120_64/bin"
$env:Path = "$mingw;$qt/bin;$env:Path"

cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$qt"
cmake --build build-release --parallel 4
```

构建完成后会生成 `build-release/appDemo.exe`。在开发机上直接运行时，程序可能从 `PATH` 中找到 Qt，因此还需要验证发布目录中的依赖是否齐全。

### Linux · Bash

示例使用 Ubuntu 22.04、Qt 6.11.2 和 GCC。生成 DEB 时需要 `dpkg-deb` 和 `dpkg-shlibdeps`，后者由 `dpkg-dev` 提供。

```bash
qt="$HOME/Qt/6.11.2/gcc_64"
export PATH="$HOME/Qt/Tools/CMake/bin:$HOME/Qt/Tools/Ninja:$PATH"

cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$qt"
cmake --build build-release --parallel 4
```

生成的可执行文件为 `build-release/appDemo`。Linux 下跳过方法一，直接阅读第三节。

## 二、方法一：在 Windows 上手动运行 windeployqt

先把 EXE 复制到独立目录，再使用与编译时同一套 Qt 中的 `windeployqt.exe`。这样收集到的 DLL 和插件会放在发布目录中，便于检查和分发。

```powershell
$dest = "build-release/stage-manual"
New-Item -ItemType Directory -Force -Path $dest | Out-Null
Copy-Item build-release/appDemo.exe -Destination $dest
& "$qt/bin/windeployqt.exe" --release --qmldir . "$dest/appDemo.exe"
```

- `--release` 选择与 Release 程序匹配的 Qt 运行库。
- `--qmldir .` 让工具从**当前工作目录**开始扫描 QML 文件里的 `import`。本项目的 `Main.qml` 就在项目根目录，所以这里可以写 `.`。如果 QML 源码都放在 `src/qml`，就改用 `--qmldir ./src/qml`。
- 最后的路径指向待部署的 EXE。默认情况下，工具会把依赖复制到这个 EXE 所在的目录及其子目录中。

`--qmldir` 指定扫描范围，`QT_QML_OUTPUT_DIRECTORY` 控制构建时的 QML 模块输出位置。这里直接扫描源码即可，无需设置后者。详见 [Qt 的 Windows 部署说明](https://doc.qt.io/qt-6/windows-deployment.html)。

部署后可以在 `build-release/stage-manual/` 下找到这些关键文件。

```text
stage-manual/
├── appDemo.exe
├── Qt6Core.dll
├── Qt6Quick.dll
├── libstdc++-6.dll
├── platforms/qwindows.dll
├── qml/QtQuick/Controls/
└── translations/
```

运行 `./build-release/stage-manual/appDemo.exe`。验证通过后，整体复制或压缩 `stage-manual` 目录即可交付。

## 三、方法二：使用 CMake install() 自动部署

### 1. 编写安装规则

项目已在 [CMakeLists.txt](CMakeLists.txt) 中配置好以下三步。

```cmake
# 1. 将应用程序放到安装前缀下的 bin 目录
install(TARGETS appDemo
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# 2. 为 appDemo 生成部署脚本，将脚本路径存入 deploy_script
qt_generate_deploy_qml_app_script(
    TARGET appDemo
    OUTPUT_SCRIPT deploy_script
)

# 3. 安装应用程序后执行部署脚本，收集运行时依赖
install(SCRIPT ${deploy_script})
```

`CMAKE_INSTALL_BINDIR` 由 `GNUInstallDirs` 定义，默认值为 `bin`。项目开头的 [`qt_standard_project_setup()`](https://doc.qt.io/qt-6/qt-standard-project-setup.html) 已自动加载该模块。这里保留相对路径，便于通过 `--prefix` 切换安装位置。

只写第一步时，安装目录里只有应用程序。后两步让 Qt 根据构建时扫描到的 QML 导入关系部署模块、插件和运行库。在 Windows 上，部署脚本内部还会调用 `windeployqt`，无需手动再跑一次。参见 [Qt 的 QML 应用部署脚本说明](https://doc.qt.io/qt-6/qt-generate-deploy-qml-app-script.html)。

### 2. 执行安装

| 命令 | 执行时机和作用 |
| --- | --- |
| `cmake -S . -B build-release …` | 配置项目，生成构建文件、安装规则和部署脚本 |
| `cmake --build build-release` | 编译应用程序并扫描 QML 导入依赖 |
| `cmake --install build-release --prefix …` | 安装已编译的程序，执行部署脚本 |

完成第一节的构建后，按平台执行安装命令。修改源码后要先重新编译，单独执行 `cmake --install` 不会触发编译。

**Windows · PowerShell**

```powershell
$prefix = "$($PWD.Path)/build-release/stage-auto".Replace('\', '/')
cmake --install build-release --prefix "$prefix"
```

**Linux · Bash**

```bash
cmake --install build-release --prefix "$PWD/build-release/stage-auto"
```

> 建议给 `--prefix` 传入绝对路径。使用 Windows 和 Qt 6.6.1 测试时，传入相对路径会导致 Qt 在生成 `qt.conf` 时报告 `Given qt.conf path is not an absolute path`。即使此时 EXE 已复制过去，部署仍未完成。

### 3. 查看发布目录

以 Windows 为例，自动部署会将程序、插件和 QML 模块分开放置。

```text
stage-auto/
├── bin/
│   ├── appDemo.exe
│   ├── Qt6Core.dll
│   └── qt.conf
├── plugins/platforms/qwindows.dll
├── qml/QtQuick/Controls/
└── translations/
```

打开自动生成的 `bin/qt.conf`，可以看到以下内容。

```ini
[Paths]
Prefix = ..
```

`..` 表示从可执行文件所在的 `bin` 向上一级，得到 `stage-auto`。Qt 会据此查找同级的 `plugins` 和 `qml` 等目录。**发布时要保留整个 `stage-auto` 目录结构**，单独复制 `bin` 会遗漏这些依赖。

| Windows 下的文件 | 手动部署（相对 `stage-manual`） | 自动部署（相对 `stage-auto`） |
| --- | --- | --- |
| 可执行程序 | `appDemo.exe` | `bin/appDemo.exe` |
| Qt 核心库 | `Qt6Core.dll` | `bin/Qt6Core.dll` |
| 平台插件 | `platforms/qwindows.dll` | `plugins/platforms/qwindows.dll` |

Windows 下运行 `./build-release/stage-auto/bin/appDemo.exe`。Linux 下运行 `./build-release/stage-auto/bin/appDemo`，Qt 共享库通常位于 `stage-auto/lib`。

## 四、使用 CPack 生成 ZIP 或 DEB

如果目标是直接生成发布包，完成第一节的 CMake 配置后，在对应平台执行同一条命令即可。

```sh
cmake --build build-release --target package
```

本项目使用 Ninja，`package` 目标会按需构建程序，再由 CPack 在临时目录中执行第三节的安装规则，最后生成发布包。**可以跳过手动部署和单独的 `cmake --install` 命令。** 手工放进 `stage-auto` 的额外文件不会自动进入包，需要交付的文件应写入安装规则。

| 构建平台 | 生成器 | 当前版本的输出示例 |
| --- | --- | --- |
| Windows | `ZIP` | `build-release/package/appDemo-1.0.0-Release-win.zip` |
| Ubuntu 22.04 x86_64 | `DEB` | `build-release/package/appdemo_1.0.0_amd64.deb` |

项目通过 `CPACK_PACKAGE_DIRECTORY` 将输出目录设为 `${CMAKE_BINARY_DIR}/package`。Windows 使用 `CPACK_PACKAGE_FILE_NAME` 拼接文件名。Linux 使用 `DEB-DEFAULT`，由 CPack 按包名、版本和架构命名。

`include(CPack)` 放在两个平台分支之后，因为它在执行时就会把当前的 `CPACK_*` 设置写入 `CPackConfig.cmake`。修改打包参数后，重新配置项目即可更新这份文件。详见 [CMake 的 CPack 模块说明](https://cmake.org/cmake/help/v3.28/module/CPack.html)。

### 检查 Linux 系统依赖

Qt 部署脚本会把应用需要的 Qt 库复制到包中，系统提供的共享库还需要由包管理器处理。Linux 分支已启用以下设置。

```cmake
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
```

[CPack 的 DEB 生成器](https://cmake.org/cmake/help/v3.30/cpack_gen/deb.html) 会调用 `dpkg-shlibdeps` 分析共享库依赖，并将结果写入 DEB 的 `Depends` 字段。可以先检查依赖并模拟安装，以下命令不会实际安装应用。

```bash
deb=./build-release/package/appdemo_1.0.0_amd64.deb
dpkg-deb --field "$deb" Package Version Architecture Depends
dpkg-deb --contents "$deb"
apt-get --simulate install "$deb"
```

正式发布前，请将 `CPACK_DEBIAN_PACKAGE_MAINTAINER` 中的示例邮箱换成实际维护者邮箱。

## 五、验证发布结果

1. **检查交付物。** 在未配置 Qt 开发环境的目标机上解压 Windows ZIP，或在测试用的 Ubuntu 桌面环境中安装 DEB。Windows 从解压目录的 `bin/appDemo.exe` 启动，Linux 安装后运行 `/usr/bin/appDemo`。
2. **检查界面。** 应显示标题为“QML 应用打包示例”的窗口。连续点击中间的按钮，确认计数从 0 逐次增加。
3. **遇到启动错误时，先核对目录。** Windows 提示找不到平台插件时，按第三节的对照表检查 `qwindows.dll` 的位置。提示 `module "QtQuick.Controls" is not installed` 时，检查发布目录下的 `qml/QtQuick/Controls`，并确认手动部署时的 `--qmldir` 覆盖了 `Main.qml`。
