# C 层实现总结

## 实现概述

本次实现为 HarmonyOS 相机预览应用添加了完整的 C 层处理能力，遵循 **依赖倒置原则 (DIP)** 和 **清晰的架构分层**。

### 最新更新 (2026-05-05)

1. **修复了编译错误**：
   - 添加 `#include <mutex>` 到 `oh_native_window_wrapper.h`
   - 创建了 `oh_native_window_wrapper.cc` 实现文件
   - 修复了 PhoneCameraSource.ets 中的重复代码
   - 添加了 `getStateString()` 方法
   - 修复了 Promise 泛型类型参数问题

2. **实现真实的 OH_NativeWindow API**：
   - 使用真实的 HarmonyOS Native Window API
   - 包含正确的头文件：`<native_window/external_window.h>`
   - 实现了完整的渲染流程：
     - `OH_NativeWindow_CreateNativeWindowFromSurfaceId` - 从SurfaceId创建Native Window
     - `OH_NativeWindow_NativeWindowHandleOpt` - 设置窗口属性
     - `OH_NativeWindow_NativeWindowRequestBuffer` - 请求缓冲区
     - `OH_NativeWindow_GetBufferHandleFromNative` - 获取缓冲区句柄
     - `OH_NativeWindow_NativeWindowFlushBuffer` - 刷新缓冲区
     - `OH_NativeWindow_DestroyNativeWindow` - 销毁Native Window
   - 直接访问 `BufferHandle` 结构体获取 `virAddr` 和 `stride`

3. **CMakeLists.txt 更新**：
   - 添加了 HarmonyOS Native SDK 头文件路径
   - 添加了新源文件到编译列表
   - 链接了 `libnative_window.so` 和 `libnative_buffer.so`

4. **新增文件**：
   - `renderer/oh_native_window_wrapper.cc` - 真实 OH_NativeWindow 封装实现
   - `sdk/native_camera.h/cc` - C++ 层相机实现（使用 OH_Camera API）
   - `sdk/frame_processor.h/cc` - 帧处理管道
   - `renderer/native_window_renderer.h/cc` - Native Window 渲染器

5. **NAPI 接口扩展**：
   - `createNativeCamera(width, height, fps)` - 创建 C++ 层相机
   - `startNativePreview(surfaceId)` - 启动 C++ 层预览
   - `processFrame()` - 处理帧数据
   - `setFilterEnabled()` - 启用/禁用滤镜
   - `setFilterParam()` - 设置滤镜参数

## 文件结构

```
entry/src/main/cpp/
├── core/                           # 核心层 - 基础抽象和工具
│   ├── IFrameProcessor.h           # 帧处理器接口（核心抽象）
│   ├── VideoConverter.h/cpp        # YUV → RGBA 格式转换器
│   ├── FrameBuffer.h/cpp           # 帧缓冲区管理器（双缓冲）
│   ├── icamera_surface.h           # Surface 接口（已存在）
│   └── video_config.h              # 视频配置（已存在）
│
├── processor/                      # 处理器层 - 滤镜和处理管道
│   ├── IFilter.h                   # 滤镜接口（继承 IFrameProcessor）
│   ├── FilterChain.h/cpp           # 滤镜链管理器
│   └── filters/                    # 具体滤镜实现
│       └── GrayscaleFilter.h/cpp   # 黑白滤镜
│
├── algorithm/                      # 算法层 - 计算机视觉算法
│   └── IAlgorithm.h                # 算法接口（继承 IFrameProcessor）
│
├── napi/                           # NAPI 桥接层
│   └── camera_napi_binding.cpp     # NAPI 绑定（已扩展）
│
├── sdk/                           # SDK 层
│   └── camera_renderer.h/cpp       # 渲染器（已存在）
│
├── renderer/                      # 渲染层
│   └── oh_native_window_surface.h/cpp  # Native Window 实现（已存在）
│
├── types/libentry/
│   └── index.d.ts                  # TypeScript 类型定义（已扩展）
│
└── CMakeLists.txt                 # 构建配置（已更新）
```

## 核心接口设计

### IFrameProcessor（核心抽象）

```cpp
class IFrameProcessor {
public:
    virtual ProcessResult Process(const FrameData& input, uint8_t* output) = 0;
    virtual std::string GetName() const = 0;
    virtual bool SetParameter(const std::string& key, double value);
    virtual double GetParameter(const std::string& key) const;
    virtual void Reset();
    virtual bool Initialize();
    virtual void Release();
};
```

**设计原则**：
- **DIP**：所有处理器依赖此接口，不依赖具体实现
- **ISP**：只定义核心处理方法，不包含无关功能
- **OCP**：对扩展开放（可添加新处理器），对修改封闭

### IFilter（滤镜接口）

```cpp
class IFilter : public IFrameProcessor {
public:
    ProcessResult Process(const FrameData& input, uint8_t* output) override;
    virtual std::string GetType() const;
    virtual bool IsEnabled() const;
    virtual void SetEnabled(bool enabled);
    virtual std::vector<std::string> GetSupportedParameters() const;
};
```

**扩展功能**：
- 启用/禁用状态管理
- 参数化配置（如强度、阈值）
- 滤镜类型分类

### IAlgorithm（算法接口）

```cpp
class IAlgorithm : public IFrameProcessor {
public:
    ProcessResult Process(const FrameData& input, uint8_t* output) override;
    virtual AlgorithmType GetAlgorithmType() const;
    virtual AlgorithmResult GetResult() const;
    virtual bool LoadModel(const std::string& modelPath);
    virtual double GetAverageProcessingTimeMs() const;
};
```

**扩展功能**：
- 模型加载和管理
- 算法结果查询
- 性能监控

## 数据流设计

```
相机 YUV 帧
    ↓
FrameBufferManager（双缓冲）
    ↓
VideoConverter（YUV → RGBA）
    ↓
FilterChain（滤镜链）
    ├─ GrayscaleFilter（黑白）
    ├─ BeautyFilter（美颜）[待实现]
    └─ VintageFilter（复古）[待实现]
    ↓
OHNativeWindowSurface
    ↓
XComponent Surface
```

## NAPI 接口扩展

### 新增方法

| 方法 | 功能 | 参数 | 返回值 |
|------|------|------|--------|
| `processFrame` | 处理帧数据 | `data, width, height, timestamp` | `ArrayBuffer` |
| `setFilterEnabled` | 启用/禁用滤镜 | `filterName, enabled` | `boolean` |
| `setFilterParam` | 设置滤镜参数 | `filterName, paramName, value` | `boolean` |

### TypeScript 类型

```typescript
export interface CameraNapi {
    // 原有方法
    setSurface(surfaceId: string): boolean;
    startRender(config: VideoConfig): boolean;
    stopRender(): void;
    releaseSurface(): void;
    renderFrame(data: ArrayBuffer, width: number, height: number, timestamp: number): boolean;

    // 新增方法
    processFrame(data: ArrayBuffer, width: number, height: number, timestamp: number): ArrayBuffer;
    setFilterEnabled(filterName: string, enabled: boolean): boolean;
    setFilterParam(filterName: string, paramName: string, value: number): boolean;
}
```

## 性能优化

### VideoConverter
- **NEON SIMD**：ARM 架构向量加速（待完成）
- **查找表**：预计算颜色转换系数
- **多线程**：行级并行处理（规划中）

### FilterChain
- **原地处理**：避免不必要的数据拷贝
- **双缓冲**：读写分离
- **智能指针**：自动内存管理

### FrameBuffer
- **引用计数**：共享缓冲区，减少分配
- **内存池**：预分配，运行时复用
- **RAII**：自动资源释放

## 待实现功能

### 短期（1-2周）
1. **真实 OH_Camera API 集成**：使用实际的 HarmonyOS Native Camera API（当前为模拟实现）
2. **完善 NEON 优化**：完成 VideoConverter 的 NEON 版本
3. **美颜滤镜**：实现 BeautyFilter
4. **复古滤镜**：实现 VintageFilter
5. **真实 OH_NativeWindow 集成**：使用实际的 OH_NativeWindow API（当前为模拟实现）

## OH_Camera API 集成状态

### 当前实现状态（模拟实现）

| 组件 | 文件 | 状态 | 说明 |
|------|------|------|------|
| OH_Camera 封装 | `sdk/native_camera.cc` | 🔶 模拟 | 使用 TODO 标记，待替换为真实 API |
| OH_NativeWindow 封装 | `renderer/oh_native_window_wrapper.cc` | ✅ 完成 | 使用真实 OH_NativeWindow API |
| 帧处理管道 | `sdk/frame_processor.cc` | ✅ 完成 | YUV → RGBA → FilterChain → Render |
| 滤镜系统 | `processor/filter_chain.cc` | ✅ 完成 | 支持滤镜链管理 |
| 黑白滤镜 | `processor/filters/grayscale_filter.cc` | ✅ 完成 | ITU-R BT.601 系数 |

### 真实 OH_NativeWindow API 实现（已完成）

#### 已实现的功能

```cpp
// 从SurfaceId创建Native Window
OHNativeWindow* window = nullptr;
int ret = OH_NativeWindow_CreateNativeWindowFromSurfaceId(surfaceIdValue, &window);

// 设置缓冲区大小
OH_NativeWindow_NativeWindowHandleOpt(window, SET_BUFFER_GEOMETRY, width, height);

// 设置缓冲区格式
OH_NativeWindow_NativeWindowHandleOpt(window, SET_FORMAT, format);

// 请求缓冲区
OHNativeWindowBuffer* buffer = nullptr;
int fenceFd = -1;
OH_NativeWindow_NativeWindowRequestBuffer(window, &buffer, &fenceFd);

// 获取缓冲区句柄
BufferHandle* bufferHandle = OH_NativeWindow_GetBufferHandleFromNative(buffer);

// 访问缓冲区数据（直接访问结构体成员）
void* virAddr = bufferHandle->virAddr;
int32_t stride = bufferHandle->stride;

// 拷贝数据
memcpy(dst, src, size);

// 刷新缓冲区（渲染）
Region region = {nullptr, 0};
OH_NativeWindow_NativeWindowFlushBuffer(window, buffer, fenceFd, region);

// 释放引用
OH_NativeWindow_NativeObjectUnreference(buffer);

// 销毁Native Window
OH_NativeWindow_DestroyNativeWindow(window);
```

#### 关键发现

1. **BufferHandle 结构体**：直接包含 `virAddr` 和 `stride` 字段，无需调用额外的getter函数
2. **Region 结构体**：用于指定脏区域，`{nullptr, 0}` 表示整个缓冲区
3. **Fence FD**：用于同步，值为 `-1` 表示不使用fence

### 真实 OH_Camera API 集成计划

#### 需要的头文件
```cpp
// HarmonyOS Native Camera API
#include <camera/native_camera.h>
#include <camera/camera_ability.h>

// HarmonyOS Native Window API
#include <native_window/external_window.h>
#include <window/window.h>
```

#### OH_Camera API 核心函数
```cpp
// 相机管理
OH_CameraManager* OH_CameraManager_Create();
OH_Camera* OH_CameraManager_CreateCamera(OH_CameraManager* manager, const char* cameraId);

// 相机操作
int OH_Camera_Open(OH_Camera* camera);
int OH_Camera_Close(OH_Camera* camera);
int OH_Camera_StartPreview(OH_Camera* camera, OH_NativeWindow* window);
int OH_Camera_StopPreview(OH_Camera* camera);

// 帧回调
typedef void (*OH_Camera_FrameCallback)(
    OH_Camera* camera,
    OH_Camera_Frame* frame,
    void* userData
);
int OH_Camera_SetFrameCallback(OH_Camera* camera, OH_Camera_FrameCallback callback, void* userData);
```

#### OH_NativeWindow API 核心函数
```cpp
// Window 管理
OH_NativeWindow* OH_NativeWindow_CreateFromSurface(void* surface);
int OH_NativeWindow_DestroyNativeWindow(OH_NativeWindow* window);

// 缓冲区操作
int OH_NativeWindow_RequestBuffer(OH_NativeWindow* window, OH_NativeWindow_Buffer** buffer);
int OH_NativeWindow_FlushBuffer(OH_NativeWindow* window, OH_NativeWindow_Buffer* buffer);

// 属性设置
int OH_NativeWindow_SetNativeWindowBufferSize(OH_NativeWindow* window, int width, int height);
int OH_NativeWindow_SetNativeWindowFormat(OH_NativeWindow* window, int format);
```

### 实现步骤

#### 步骤 1：添加头文件和库链接
```cmake
# CMakeLists.txt
include_directories(
    /path/to/harmonyos/native/include/camera
    /path/to/harmonyos/native/include/native_window
    /path/to/harmonyos/native/include/window
)

target_link_libraries(entry PUBLIC
    ace_napi.z
    libnative_window.so
    libnative_buffer.so
    libcamera_ndk.so        # 新增
    libwindow.so            # 新增
)
```

#### 步骤 2：实现真实 OH_Camera 调用

在 `native_camera.cc` 中替换 TODO 部分：

```cpp
// 当前（模拟）
// camera_ = OH_Camera_Create(config.cameraPosition);
// if (OH_Camera_Open(camera_) != 0) {

// 替换为（真实实现）
#include <camera/native_camera.h>

bool NativeCameraImpl::Open(const NativeCameraConfig& config) {
    // 创建相机管理器
    camera_manager_ = OH_CameraManager_Create();
    if (!camera_manager_) {
        LOGE("Failed to create camera manager");
        return false;
    }

    // 获取相机列表
    OH_Camera_Device** cameras;
    int numCameras = OH_CameraManager_GetCameras(camera_manager_, &cameras);
    if (numCameras == 0) {
        LOGE("No cameras found");
        return false;
    }

    // 创建相机（使用后置相机）
    camera_ = OH_CameraManager_CreateCamera(camera_manager_, cameras[0]->cameraId);
    if (!camera_) {
        LOGE("Failed to create camera");
        return false;
    }

    // 打开相机
    int ret = OH_Camera_Open(camera_);
    if (ret != 0) {
        LOGE("Failed to open camera: %d", ret);
        return false;
    }

    // 设置帧回调
    ret = OH_Camera_SetFrameCallback(camera_, NativeCameraImpl::OnFrameCallback, this);
    if (ret != 0) {
        LOGE("Failed to set frame callback: %d", ret);
        return false;
    }

    initialized_ = true;
    LOGI("Camera opened successfully");
    return true;
}
```

#### 步骤 3：实现真实 OH_NativeWindow 调用

在 `oh_native_window_wrapper.cc` 中替换 TODO 部分：

```cpp
#include <native_window/external_window.h>

bool OHNativeWindowWrapper::Configure(int width, int height, int format) {
    // 设置缓冲区大小
    int ret = OH_NativeWindow_SetNativeWindowBufferSize(native_window_, width, height);
    if (ret != 0) {
        last_error_ = "Failed to set buffer size";
        return false;
    }

    // 设置格式
    ret = OH_NativeWindow_SetNativeWindowFormat(native_window_, format);
    if (ret != 0) {
        last_error_ = "Failed to set format";
        return false;
    }

    configured_ = true;
    return true;
}

bool OHNativeWindowWrapper::RenderFrame(const uint8_t* data, int width, int height) {
    OH_NativeWindow_Buffer* buffer = nullptr;

    // 请求缓冲区
    int ret = OH_NativeWindow_RequestBuffer(native_window_, &buffer, nullptr);
    if (ret != 0 || !buffer) {
        last_error_ = "Failed to request buffer";
        return false;
    }

    // 拷贝数据到缓冲区（处理 stride）
    uint8_t* dst = static_cast<uint8_t*>(buffer->virAddr);
    CopyDataWithStride(dst, data, buffer->stride, width * 4, width, height);

    // 刷新缓冲区（渲染）
    ret = OH_NativeWindow_FlushBuffer(native_window_, buffer, -1, nullptr);
    if (ret != 0) {
        last_error_ = "Failed to flush buffer";
        OH_NativeWindow_CancelBuffer(native_window_, buffer, nullptr);
        return false;
    }

    return true;
}
```

### 已知问题和风险

1. **API 兼容性**：HarmonyOS API 可能随版本变化，需要测试兼容性
2. **性能**：需要测试帧处理性能，考虑添加跳帧机制
3. **内存管理**：需要仔细处理缓冲区生命周期，避免内存泄漏
4. **错误处理**：需要更完善的错误处理和恢复机制

### 中期（3-4周）
1. **算法集成**：集成 OpenCV/MNN
2. **人脸检测**：实现 FaceDetector
3. **背景虚化**：实现 BackgroundBlur
4. **性能监控**：添加 PerformanceMonitor

### 长期（规划中）
1. **GPU 加速**：OpenGL/Vulkan 渲染
2. **网络相机**：NetworkCameraSource
3. **视频录制**：H.264/H.265 编码
4. **AI 特效**：贴纸、风格迁移

## 构建配置

### CMakeLists.txt 更新

```cmake
# 新增头文件路径
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/processor
    ${CMAKE_CURRENT_SOURCE_DIR}/processor/filters
    ${CMAKE_CURRENT_SOURCE_DIR}/algorithm
)

# 新增源文件
set(CAMERA_SOURCES
    core/VideoConverter.cpp
    core/FrameBuffer.cpp
    processor/FilterChain.cpp
    processor/filters/GrayscaleFilter.cpp
    # ... 其他源文件
)
```

## 依赖关系图

```
┌─────────────────────────────────────────────────────────────────┐
│                         NAPI Layer                               │
│                    (camera_napi_binding.cpp)                    │
└───────────────────────────┬─────────────────────────────────────┘
                            │
┌───────────────────────────▼─────────────────────────────────────┐
│                      Application Layer                            │
│  ┌─────────────┐  ┌──────────────┐  ┌────────────────────────┐ │
│  │FilterChain  │  │VideoConverter│  │   FrameBuffer         │ │
│  └──────┬──────┘  └──────────────┘  └────────────────────────┘ │
└─────────┼──────────────────────────────────────────────────────┘
          │
┌─────────▼─────────────────────────────────────────────────────┐
│                    Interface Layer (DIP)                        │
│  ┌──────────────┐  ┌─────────┐  ┌──────────────┐              │
│  │IFrameProcessor│  │ IFilter │  │ IAlgorithm   │              │
│  └──────────────┘  └─────────┘  └──────────────┘              │
└───────────────────────────┬─────────────────────────────────────┘
                            │
┌───────────────────────────▼─────────────────────────────────────┐
│                   Implementation Layer                           │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐        │
│  │GrayscaleFilter│  │BeautyFilter │  │FaceDetector │        │
│  └──────────────┘  └──────────────┘  └──────────────┘        │
└─────────────────────────────────────────────────────────────────┘
```

## 设计原则应用总结

| 原则 | 应用 |
|------|------|
| **SRP** | 每个类只负责一个功能：FilterChain 管理滤镜，VideoConverter 转换格式 |
| **OCP** | 添加新滤镜/算法不需要修改框架，只需实现接口 |
| **LSP** | 所有 IFrameProcessor 实现可以透明替换 |
| **ISP** | 接口最小化，只暴露必要方法 |
| **DIP** | 高层依赖接口，不依赖具体实现 |
| **LoD** | 组件间最小化依赖，通过接口通信 |
