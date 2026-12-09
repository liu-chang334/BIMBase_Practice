cmake_minimum_required(VERSION 3.24) # 设置最低 CMake 版本
project(BIMBaseSweep LANGUAGES CXX) # 创建 C++ 工程

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8) # 检查编译环境
    message(FATAL_ERROR "BIMBaseSweep requires Windows x64 and MSVC.") # 提示平台要求
endif() # 结束环境检查

set(workspace_settings "${CMAKE_CURRENT_SOURCE_DIR}/.vscode/settings.json") # 定位工作区路径配置
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${workspace_settings}") # 路径配置修改后重新配置
file(READ "${workspace_settings}" settings_json) # 读取工作区设置
string(JSON BIMBASE_SDK_ROOT GET "${settings_json}" cmake.configureSettings BIMBASE_SDK_ROOT) # 读取 BIMBase SDK 根目录
string(JSON Qt6_DIR GET "${settings_json}" cmake.configureSettings Qt6_DIR) # 读取 Qt CMake 包目录
set(sdk_include "${BIMBASE_SDK_ROOT}/Include") # 定位 SDK 头文件
set(sdk_lib "${BIMBASE_SDK_ROOT}/Lib/Release") # 定位 SDK 发布库
if(NOT EXISTS "${sdk_include}/BPData/BPDataAPI.h") # 检查 SDK 路径
    message(FATAL_ERROR "Check BIMBASE_SDK_ROOT in ${workspace_settings}.") # 提示修改工作区 SDK 路径
endif() # 结束 SDK 检查

set(CMAKE_CXX_STANDARD 17) # 使用 C++17
set(CMAKE_CXX_STANDARD_REQUIRED ON) # 要求编译器支持 C++17
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreadedDLL) # 使用 /MD 运行库
set(package_dir "${CMAKE_CURRENT_BINARY_DIR}/package/$<CONFIG>") # 设置各配置的交付目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${package_dir}") # 将 EXE 和 DLL 输出到交付目录

if(NOT EXISTS "${Qt6_DIR}/Qt6Config.cmake") # 检查 Qt 配置文件
    message(FATAL_ERROR "Check Qt6_DIR in ${workspace_settings}.") # 提示修改工作区 Qt 路径
endif() # 结束 Qt 检查
find_package(Qt6 REQUIRED COMPONENTS Widgets) # 从配置的 Qt 套件查找 Widgets
get_target_property(qmake Qt6::qmake IMPORTED_LOCATION) # 获取 Qt 工具位置
get_filename_component(qt_bin "${qmake}" DIRECTORY) # 提取 Qt 工具目录
find_program(qt_deploy windeployqt HINTS "${qt_bin}" REQUIRED NO_DEFAULT_PATH NO_CACHE) # 查找当前套件的 Qt 部署工具
add_executable(SweepLayoutChooser WIN32 src/LayoutChooser.cpp) # 创建 Qt 弹窗程序
target_compile_options(SweepLayoutChooser PRIVATE /utf-8) # 按 UTF-8 编译弹窗
target_link_libraries(SweepLayoutChooser PRIVATE Qt6::Widgets) # 链接 Qt 控件库
add_custom_command(TARGET SweepLayoutChooser POST_BUILD # 在弹窗构建后部署 Qt
    COMMAND "${qt_deploy}" --release --no-translations --no-compiler-runtime "$<TARGET_FILE:SweepLayoutChooser>" # 复制 Qt 运行库及插件
    VERBATIM) # 保留路径中的空格和特殊字符

set(CMAKE_MFC_FLAG 2) # 使用共享 MFC
add_library(BIMBaseSweep SHARED # 创建 BIMBase 插件 DLL
    src/Plugin.cpp src/Sweep.cpp src/Layout.cpp # 编译入口、扫掠体和布置工具
    src/Edit.cpp src/Tree.cpp include/Sdk.h include/Sweep.h) # 加入编辑、结构树和头文件
set_target_properties(BIMBaseSweep SweepLayoutChooser PROPERTIES VS_GLOBAL_UseStructuredOutput false) # 兼容 MSVC 中文路径诊断
target_compile_definitions(BIMBaseSweep PRIVATE UNICODE _UNICODE _AFXDLL NOMINMAX _CRT_SECURE_NO_WARNINGS _HAS_STD_BYTE=0) # 匹配 SDK 和 MFC 编译宏
target_compile_options(BIMBaseSweep PRIVATE /source-charset:.936 /execution-charset:utf-8 /bigobj /Zc:__cplusplus) # 兼容旧 SDK 编码和大型对象文件
target_include_directories(BIMBaseSweep PRIVATE include) # 引入项目头文件
target_include_directories(BIMBaseSweep SYSTEM PRIVATE # 引入外部 SDK 头文件
    "${sdk_include}" "${sdk_include}/P3DCore" "${sdk_include}/Share" "${sdk_include}/Share/TgGe") # 指定 SDK 头文件目录
target_precompile_headers(BIMBaseSweep PRIVATE include/Sdk.h) # 预编译 SDK 头文件
target_link_directories(BIMBaseSweep PRIVATE # 设置 SDK 库搜索路径
    "${sdk_lib}" "${sdk_lib}/P3DCore" "${sdk_lib}/Share" "${sdk_lib}/Share/BcgFrame") # 指定 SDK 库目录
target_link_libraries(BIMBaseSweep PRIVATE # 链接 BIMBase SDK
    P3DDC P3DGeomBase P3DGeomObject # 链接几何库
    BPPlatform BPDataCore BPApp BPCoordInput BPProjectTree BPPluginManager) # 链接平台、数据、输入和插件库

find_program(powershell powershell REQUIRED) # 查找 Schema 编码脚本所用的 PowerShell
set(schema_name "SweepCourse.01.00.pkpmschema") # 设置带版本的 Schema 文件名
set(schema_xml "${CMAKE_CURRENT_SOURCE_DIR}/schema/${schema_name}.xml") # 定位 Schema 源文件
set(schema_data "${package_dir}/Schemas/${schema_name}.dat") # 设置 Schema 交付路径
set(schema_encoder "${CMAKE_CURRENT_SOURCE_DIR}/support/EncodeSchema.ps1") # 定位 Schema 编码脚本
add_custom_command(OUTPUT "${schema_data}" # 声明生成的 Schema
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${package_dir}/Schemas" # 创建 Schema 输出目录
    COMMAND "${powershell}" -NoProfile -ExecutionPolicy Bypass -File "${schema_encoder}" # 执行本项目编码脚本
        -Source "${schema_xml}" -Destination "${schema_data}" # 传入 Schema 输入和输出路径
    DEPENDS "${schema_xml}" "${schema_encoder}" VERBATIM) # 输入变动时重新编码
add_custom_target(SweepSchema DEPENDS "${schema_data}") # 创建 Schema 构建目标
add_dependencies(BIMBaseSweep SweepLayoutChooser SweepSchema) # 构建插件时同时生成弹窗和 Schema
file(GENERATE OUTPUT "${package_dir}/SweepCourse.plugin" # 按构建配置生成插件清单
    INPUT "${CMAKE_CURRENT_SOURCE_DIR}/support/SweepCourse.plugin.in") # 读取清单模板并填入交付路径
