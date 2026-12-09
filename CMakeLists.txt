# 设置最低 CMake 版本
cmake_minimum_required(VERSION 3.16)
# 设置项目名称和语言
project(CAEStudio LANGUAGES CXX)
enable_testing()
# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# 查找 Qt 库
find_package(Qt6 CONFIG REQUIRED COMPONENTS Widgets)
# 创建布局选择器可执行文件
add_executable(SweepLayoutChooser WIN32
    src/LayoutChooser.cpp
    include/LayoutChooser.h
)
target_include_directories(SweepLayoutChooser PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
# 设置编译选项, 防止中文乱码
target_compile_options(SweepLayoutChooser PRIVATE /utf-8)
# 传头文件路径, 链接 Qt 库
target_link_libraries(SweepLayoutChooser PRIVATE Qt6::Widgets)
# 启用共享 MFC
set(CMAKE_MFC_FLAG 2)
# 创建 BIMBase 插件 DLL
add_library(BIMBaseSweep SHARED
    src/Plugin.cpp
    src/Sweep.cpp
    src/Layout.cpp
    src/Edit.cpp
    src/Tree.cpp
    include/Plugin.h
    include/Sweep.h
    include/Sdk.h
    include/Layout.h
    include/LayoutChooser.h
    include/Edit.h
    include/Tree.h
)
# 设置编译选项, 防止中文乱码
target_compile_options(BIMBaseSweep PRIVATE
    /source-charset:.936
    /execution-charset:utf-8
)
# 定义 MFC 宏
target_compile_definitions(BIMBaseSweep PRIVATE
    UNICODE
    _UNICODE
    _AFXDLL
    NOMINMAX
    _CRT_SECURE_NO_WARNINGS
    _HAS_STD_BYTE=0
)
# 添加头文件搜索路径
target_include_directories(BIMBaseSweep PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${BIMBASE_SDK_ROOT}/Include"
    "${BIMBASE_SDK_ROOT}/Include/P3DCore"
    "${BIMBASE_SDK_ROOT}/Include/Share"
    "${BIMBASE_SDK_ROOT}/Include/Share/TgGe"
)
# 添加链接库搜索路径
target_link_directories(BIMBaseSweep PRIVATE
    "${BIMBASE_SDK_ROOT}/Lib/Release"
    "${BIMBASE_SDK_ROOT}/Lib/Release/P3DCore"
    "${BIMBASE_SDK_ROOT}/Lib/Release/Share/BcgFrame"
)
# 链接sdk库
target_link_libraries(BIMBaseSweep PRIVATE
    P3DDC
    P3DGeomBase
    P3DGeomObject
    BPPlatform
    BPDataCore
    BPApp
    BPCoordInput
    BPProjectTree
    BPPluginManager
)
