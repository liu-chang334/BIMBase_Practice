# BIMBase 扫掠体课程作业

本项目使用 C++17、BIMBase C++ SDK 和 Qt Widgets。扫掠体以三个路径控制点和圆截面定义。直线路径生成圆形拉伸体，弯曲路径使用 SDK 的圆管样条扫掠。工程文件保存三个控制点、半径、构件名称、颜色和线宽。

## 构建和加载

使用带 **C++ 桌面开发**和 **MFC x64** 组件的 Visual Studio，以及 CMake 和 Qt 6 的 MSVC x64 套件。在 `.vscode/settings.json` 中配置 `cmake.cmakePath`、`BIMBASE_SDK_ROOT` 和 `Qt6_DIR`。其中 `Qt6_DIR` 指向 Qt 安装目录下的 `lib/cmake/Qt6`。

```powershell
$settings = Get-Content .vscode/settings.json -Raw -Encoding UTF8 | ConvertFrom-Json
$cmake = $settings.'cmake.cmakePath'
& $cmake -S . -B build -G 'Visual Studio 18 2026' -T host=x64 -A x64
& $cmake --build build --config Release
```

构建结果在 `build/package/Release`，包括 `BIMBaseSweep.dll`、`SweepCourse.plugin`、`Schemas`、Qt 弹窗及其运行库。将 `SweepCourse.plugin` 放到 BIMBase 安装根目录，与 `BIMBase.exe` 同级，重启 BIMBase 后打开新建的测试工程。清单使用构建时生成的绝对路径。移动构建目录后，需要同步修改清单中的 `EntryAssembly` 和 `SchemaPath`。

## 操作

| 命令 | 操作 |
| --- | --- |
| `sweepCourseLayout` | 打开 Qt 弹窗，选择路径布置或截面布置。 |
| `sweepCoursePath` | 点选起点、路径中间点和终点。取两点后右键可快速生成直线扫掠体。默认圆截面半径为 200 个模型长度单位。 |
| `sweepCourseSection` | 激活临时工作平面。先点圆心，再点圆周点。从圆心沿该平面法向生成长度为 3000 个模型长度单位的直线扫掠体。 |
| `sweepCourseTree` | 打开或刷新 BIMBase 的“扫掠体结构树”。双击节点可在当前模型中选中构件。从节点重命名可修改构件名称。 |

两种布置均支持鼠标捕捉、动态预览和平台追踪器取点。如果平台将文本交给工具，可用世界坐标 `x,y,z` 输入点位。截面模式会把两点投影到取圆心时的工作平面上。

选中构件后，在属性面板修改**文本名称、浮点半径、整数线宽、颜色**和各路径控制点坐标。拖动三个路径夹点可以修改路径。使用 BIMBase 的通用移动、复制和删除工具可编辑扫掠体。完成增删或重命名后，再次执行 `sweepCourseTree` 更新树中的名称和节点。

## 验收步骤

1. 在 Qt 弹窗选择路径布置，依次取 `0,0,0`、`1500,1200,0`、`3000,0,0`，观察弯管和动态预览。另取两个不同点并右键，检查直线扫掠。
2. 用截面布置在同一工作平面取圆心和圆周点，切换到轴测视图，检查轴线法向和圆截面半径。重合点应被拒绝。
3. 修改名称、半径、线宽和颜色，拖动路径夹点，再分别移动、复制和删除。检查复制体的参数与源对象一致，拖动和属性修改后几何随参数更新。
4. 刷新结构树，双击构件节点并重命名。保存并重新打开工程，检查名称、路径和样式，再执行 `sweepCourseTree` 检查节点。

## 源码

作业源文件放在 `src/`，头文件放在 `include/`。项目从根目录的 `CMakeLists.txt` 配置。

| 文件 | 内容 |
| --- | --- |
| `schema/SweepCourse.01.00.pkpmschema.xml` | 继承 `PBM_CommonData:PBGraphicElement` 的数据类声明。构建时生成 SDK 使用的 `.pkpmschema.dat`。 |
| `include/Sweep.h`、`include/Sdk.h` | 扫掠体类声明和 BIMBase SDK 公共头文件。 |
| `src/Sweep.cpp` | 对象序列化、几何生成和显示样式。 |
| `src/Layout.cpp`、`src/LayoutChooser.cpp` | 两种布置工具、工作平面、追踪器和 Qt 弹窗。 |
| `src/Edit.cpp`、`src/Tree.cpp` | 属性、夹点、通用工具和项目树。 |
