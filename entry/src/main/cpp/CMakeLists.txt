# CMakeLists.txt - 鸿蒙 Native C++ 构建配置
#
# ============================================================================
# 【文件说明】
# 本文件定义了Native C++代码的编译规则
#
# 【设计原则应用】
# 1. 【单一职责原则 SRP】
#    - 只负责编译配置
#    - 不包含业务逻辑
#
# 【新人学习笔记】
# - "CMake"：跨平台的构建工具
# - "CMakeLists.txt"：CMake的配置文件
# - 定义了如何编译和链接C++代码
#
# 【Android类比】
# 类似于Android的Android.mk或build.gradle
# ============================================================================
cmake_minimum_required(VERSION 3.5)

# 设置 C++ 标准
# 【新人学习笔记】
# - C++17是现代C++的标准
# - 包含了std::shared_ptr、std::atomic等特性
# - 这些特性在分层架构中大量使用
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(CameraStreamDemo)

# ============================================================================
# 头文件搜索路径
# ============================================================================
# 【新人学习笔记】
# - "include_directories"：告诉编译器在哪里找头文件
# - 这样在代码中可以使用 #include "core/xxx.h"
# - 不需要写完整的相对路径
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/renderer
    ${CMAKE_CURRENT_SOURCE_DIR}/sdk
    ${CMAKE_CURRENT_SOURCE_DIR}/napi
    ${CMAKE_CURRENT_SOURCE_DIR}/types/libentry
)

# ============================================================================
# 源文件列表 - 按分层架构组织
# ============================================================================
# 【设计原则：共同复用原则 CRP】
# 相关的文件组织在一起，便于复用和维护
#
# 【新人学习笔记】
# - 定义所有需要编译的C++源文件
# - 按照分层架构组织
# - 便于理解和维护
set(CAMERA_SOURCES
    # -------------------------------------------------------------------------
    # NAPI层 - ArkTS与C++的桥梁
    # -------------------------------------------------------------------------
    # 【设计原则：接口隔离 ISP】
    # - 只暴露必要的接口给ArkTS
    # - 隐藏内部实现细节
    napi/camera_napi_binding.cpp

    # -------------------------------------------------------------------------
    # SDK层 - 核心业务逻辑
    # -------------------------------------------------------------------------
    # 【设计原则：依赖倒置 DIP】
    # - 依赖抽象接口
    # - 不依赖具体实现
    sdk/camera_renderer.cpp

    # -------------------------------------------------------------------------
    # 渲染层 - Surface实现
    # -------------------------------------------------------------------------
    # 【设计原则：里氏替换 LSP】
    # - 实现ICameraSurface接口
    # - 可以透明替换其他实现
    renderer/oh_native_window_surface.cpp
)

# ============================================================================
# 动态库构建目标
# ============================================================================
# 【新人学习笔记】
# - "add_library"：定义一个编译目标
# - "SHARED"：表示编译成动态库（.so文件）
# - "entry"：目标名称，生成libentry.so
# - 对应ArkTS中的：import cameraNapi from 'libentry.so';
#
# 【分层架构对应】
# ArkTS (Index.ets)
#   ↓ 调用
# NAPI层 (camera_napi_binding.cpp)
#   ↓ 调用
# SDK层 (camera_renderer.cpp)
#   ↓ 使用
# 渲染层 (oh_native_window_surface.cpp)
add_library(entry SHARED
    ${CAMERA_SOURCES}
)

# ============================================================================
# 链接系统库
# ============================================================================
# 【新人学习笔记】
# - "target_link_libraries"：指定要链接的库
# - "ace_napi.z"：鸿蒙NAPI必需库
# - 提供NAPI API（napi_xxx函数）
#
# 【Android类比】
# 类似于Android的LOCAL_LDLIBS
target_link_libraries(entry PUBLIC
    ace_napi.z
)

# ============================================================================
# 编译选项
# ============================================================================
# 【新人学习笔记】
# - 设置编译器的警告选项
# - 帮助发现代码中的问题
target_compile_options(entry PUBLIC
    -Wall                            # 显示所有警告
    -Wextra                          # 显示额外的警告
    # -Werror                       # 注释掉：在某些环境下会将工具链警告转为错误
    -Wno-unused-command-line-argument  # 忽略未使用的命令行参数警告
)

# ============================================================================
# 备注 - 扩展说明
# ============================================================================
# 【当前状态】
# 项目使用MockSurface进行模拟渲染
#
# 【未来扩展】
# 当需要接入真实OHNativeWindow时：
# 1. 取消 HAS_NATIVE_WINDOW 的宏定义注释
# 2. 在 include_directories 中添加 OHNativeWindow 头文件路径
# 3. 在 target_link_libraries 中添加 native_window 相关库
# 4. 在 oh_native_window_surface.cpp 中启用真实渲染代码
#
# 【示例】
# add_definitions(-DHAS_NATIVE_WINDOW=1)
# target_link_libraries(entry PUBLIC
#     ace_napi.z
#     libnative_window.so
#     libhilog.so
# )
