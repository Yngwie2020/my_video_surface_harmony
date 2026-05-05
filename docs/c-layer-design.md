# C 层架构设计文档 - 滤镜和视频算法扩展

## 文档信息

| 属性 | 值 |
|------|------|
| 创建日期 | 2026-05-05 |
| 版本 | 1.0 |
| 作者 | Claude Code |
| 状态 | 设计中 |

---

## 1. 概述

### 1.1 背景

当前相机预览应用使用 HarmonyOS Camera API 直接输出到 XComponent Surface，完全绕过了 C++ 渲染层。为了支持后期扩展滤镜、视频算法等功能，需要设计一个新的架构，使相机帧数据能够流经 C++ 层进行处理。

### 1.2 设计目标

1. **可扩展性**：支持添加各种滤镜（美颜、黑白、复古等）和算法（人脸识别、超分辨率等）
2. **性能**：最小化 ArkTS 和 C++ 之间的数据拷贝开销
3. **兼容性**：保持现有架构不变，通过扩展实现新功能
4. **可测试性**：各组件解耦，便于单元测试

---

## 2. 当前架构分析

### 2.1 数据流

```
Index.ets (UI)
    ↓
CameraViewModel.ets
    ↓
CameraManager.ets
    ↓
CameraService.ets / PhoneCameraSource.ets
    ↓
@kit.CameraKit (HarmonyOS Camera API)
    ↓
XComponent Surface (直接输出，绕过 C++)
```

### 2.2 问题分析

1. **C++ 层未被使用**：现有的 `CameraRenderer`、`OHNativeWindowSurface` 等类处于 Mock 模式
2. **无帧处理能力**：相机帧直接输出到 Surface，无法进行滤镜或算法处理
3. **NAPI 接口未集成**：`camera_napi_binding.cpp` 存在但未被 TypeScript 调用

---

## 3. 新架构设计

### 3.1 整体架构图

参见 `docs/c-layer-architecture.svg`

### 3.2 数据流（新架构）

```
Index.ets (UI)
    ↓ startPreview()
CameraViewModel.ets
    ↓ startPreview()
CameraManager.ets
    ↓ initialize()
CameraService.ets / PhoneCameraSource.ets
    ↓ 相机帧回调 (YUV)
FrameBufferManager.ets (新增)
    ↓ processFrame(buffer) NAPI 调用
NAPI Bridge: camera_napi_binding.cpp
    ↓ C++ 调用
CameraRenderer
    ↓
  ├─ YUV → RGBA 转换器
  └─ 帧处理管道
      ↓
      ├─ FilterChain (滤镜链)
      │   ├─ BeautyFilter (美颜)
      │   ├─ GrayscaleFilter (黑白)
      │   └─ VintageFilter (复古)
      ├─ AlgoProcessor (算法处理器)
      │   ├─ FaceDetector (人脸检测)
      │   └─ SuperResolution (超分辨率)
      └─ AIEffects (AI 特效)
          ├─ BackgroundBlur (背景虚化)
          └─ StickerOverlay (贴纸叠加)
      ↓
OHNativeWindowSurface (真实实现)
    ↓ 渲染到
XComponent Surface
```

### 3.3 层级说明

| 层级 | 组件 | 职责 |
|------|------|------|
| **UI 层** | Index.ets, CameraViewModel.ets | UI 渲染和状态管理 |
| **业务层** | CameraManager.ets | 业务逻辑协调 |
| **服务层** | CameraService.ets, PhoneCameraSource.ets | 相机数据源管理 |
| **帧缓冲层**（新增） | FrameBufferManager.ets | ArkTS-C++ 帧数据传递 |
| **NAPI 桥接层** | camera_napi_binding.cpp | TypeScript-C++ 通信桥梁 |
| **C++ 核心层** | CameraRenderer, VideoConverter | 渲染生命周期管理、格式转换 |
| **滤镜/算法层**（新增） | FilterChain, AlgoProcessor, AIEffects | 帧处理和特效 |
| **渲染层** | OHNativeWindowSurface | Native Window 渲染 |

---

## 4. 核心组件设计

### 4.1 FrameBufferManager (ArkTS)

**职责**：管理 ArkTS 和 C++ 之间的帧数据传递

**接口设计**：
```typescript
export interface FrameBufferManager {
  /**
   * 发送原始帧到 C++ 处理
   * @param buffer YUV 格式的帧数据
   * @param width 宽度
   * @param height 高度
   * @param timestamp 时间戳
   * @returns 处理后的 RGBA 数据
   */
  processFrame(
    buffer: ArrayBuffer,
    width: number,
    height: number,
    timestamp: number
  ): Promise<ArrayBuffer>;

  /**
   * 启用/禁用滤镜
   * @param filterName 滤镜名称
   * @param enabled 是否启用
   */
  setFilterEnabled(filterName: string, enabled: boolean): Promise<void>;

  /**
   * 设置滤镜参数
   * @param filterName 滤镜名称
   * @param params 参数对象
   */
  setFilterParams(filterName: string, params: Record<string, number>): Promise<void>;
}
```

**实现要点**：
- 使用 SharedArrayBuffer 减少 C++ 拷贝开销（如果支持）
- 管理 C++ 端的生命周期（初始化、释放）
- 处理异步调用和错误

### 4.2 NAPI 扩展接口

**新增方法**：
```cpp
// camera_napi_binding.cpp 新增导出

/**
 * 处理一帧数据
 * @param data 输入数据（YUV 或 RGBA）
 * @param width 宽度
 * @param height 高度
 * @param timestamp 时间戳
 * @returns 处理后的 RGBA 数据
 */
napi_value ProcessFrame(napi_env env, napi_callback_info info);

/**
 * 启用/禁用滤镜
 * @param filterName 滤镜名称
 * @param enabled 是否启用
 */
napi_value SetFilterEnabled(napi_env env, napi_callback_info info);

/**
 * 设置滤镜参数
 * @param filterName 滤镜名称
 * @param paramName 参数名称
 * @param value 参数值
 */
napi_value SetFilterParam(napi_env env, napi_callback_info info);
```

### 4.3 FilterChain (C++)

**职责**：管理多个滤镜的串联执行

**类设计**：
```cpp
namespace camera_stream {
namespace processor {

class IFilter {
public:
    virtual ~IFilter() = default;
    virtual bool Process(uint8_t* data, int width, int height) = 0;
    virtual std::string GetName() const = 0;
};

class FilterChain {
public:
    void AddFilter(std::shared_ptr<IFilter> filter);
    void RemoveFilter(const std::string& name);
    void SetFilterEnabled(const std::string& name, bool enabled);
    bool ProcessFrame(uint8_t* data, int width, int height);

private:
    std::vector<std::shared_ptr<IFilter>> filters_;
    std::unordered_map<std::string, bool> enabled_;
};

} // namespace processor
} // namespace camera_stream
```

**内置滤镜**：
| 滤镜类 | 功能 | 可调参数 |
|--------|------|----------|
| `BeautyFilter` | 美颜 | smoothness, brightness, contrast |
| `GrayscaleFilter` | 黑白 | intensity |
| `VintageFilter` | 复古 | vignette, sepia, grain |
| `ColorBalanceFilter` | 色彩平衡 | temperature, tint |
| `SharpenFilter` | 锐化 | amount |

### 4.4 AlgoProcessor (C++)

**职责**：执行计算机视觉算法

**类设计**：
```cpp
namespace camera_stream {
namespace algorithm {

class IAlgorithm {
public:
    virtual ~IAlgorithm() = default;
    virtual bool Process(const uint8_t* input, uint8_t* output,
                        int width, int height) = 0;
    virtual std::string GetName() const = 0;
};

class AlgoProcessor {
public:
    void RegisterAlgorithm(std::shared_ptr<IAlgorithm> algo);
    void SetAlgorithmEnabled(const std::string& name, bool enabled);
    bool ProcessFrame(const uint8_t* input, uint8_t* output,
                     int width, int height);

private:
    std::vector<std::shared_ptr<IAlgorithm>> algorithms_;
};

} // namespace algorithm
} // namespace camera_stream
```

**内置算法**：
| 算法类 | 功能 | 依赖 |
|--------|------|------|
| `FaceDetector` | 人脸检测 | OpenCV / MNN |
| `SuperResolution` | 超分辨率 | NCNN / MNN |
| `ObjectTracker` | 目标跟踪 | 自研 |
| `Segmentation` | 语义分割 | Deeplab |

---

## 5. 数据格式与转换

### 5.1 HarmonyOS 相机输出格式

HarmonyOS Camera API 输出 **YUV_420_888** 格式：
- Y 平面：亮度，占 `width × height` 字节
- U 平面：色度（蓝色），占 `width × height / 4` 字节
- V 平面：色度（红色），占 `width × height / 4` 字节

### 5.2 YUV → RGBA 转换

**实现位置**：`VideoConverter` 类

**转换公式**：
```cpp
// YUV 到 RGB 转换
int C = D - 128;
int R = Y + ((298 * C + 409 * E + 128) >> 8);
int G = Y + ((298 * C - 100 * D - 208 * E + 128) >> 8);
int B = Y + ((298 * C + 516 * D + 128) >> 8);
```

**性能优化**：
- 使用 NEON SIMD 指令加速（ARM 架构）
- 多线程并行处理（行级或块级）
- 查找表优化（LUT）

### 5.3 帧缓冲区管理

**内存策略**：
1. **双缓冲**：避免处理时阻塞相机回调
2. **内存池**：预分配固定数量的缓冲区，减少 malloc/free
3. **引用计数**：使用 `std::shared_ptr` 管理缓冲区生命周期

---

## 6. 实现步骤

### 阶段 1：基础设施（1-2 周）

| 任务 | 描述 | 文件 |
|------|------|------|
| 1.1 | 创建 FrameBufferManager ArkTS 类 | `sdk/FrameBufferManager.ets` |
| 1.2 | 扩展 NAPI 接口 | `napi/camera_napi_binding.cpp` |
| 1.3 | 更新 TypeScript 类型定义 | `types/libentry/index.d.ts` |
| 1.4 | 实现视频格式转换器 | `core/VideoConverter.cpp/h` |

### 阶段 2：C++ 渲染器集成（2-3 周）

| 任务 | 描述 | 文件 |
|------|------|------|
| 2.1 | 实现 OHNativeWindow 真实集成 | `renderer/oh_native_window_surface.cpp` |
| 2.2 | 实现 CameraRenderer 流程控制 | `sdk/camera_renderer.cpp` |
| 2.3 | 添加双缓冲支持 | `core/FrameBuffer.cpp/h` |
| 2.4 | 集成测试 | `test/RenderTest.cpp` |

### 阶段 3：滤镜系统（2-3 周）

| 任务 | 描述 | 文件 |
|------|------|------|
| 3.1 | 实现 FilterChain 基础框架 | `processor/FilterChain.cpp/h` |
| 3.2 | 实现基础滤镜（黑白、复古） | `processor/filters/*.cpp/h` |
| 3.3 | 实现美颜滤镜 | `processor/filters/BeautyFilter.cpp/h` |
| 3.4 | ArkTS 参数绑定 | `viewmodel/FilterViewModel.ets` |

### 阶段 4：算法集成（3-4 周）

| 任务 | 描述 | 文件 |
|------|------|------|
| 4.1 | 集成 OpenCV/MNN | `CMakeLists.txt` |
| 4.2 | 实现人脸检测 | `algorithm/FaceDetector.cpp/h` |
| 4.3 | 实现背景虚化 | `algorithm/BackgroundBlur.cpp/h` |
| 4.4 | 性能优化 | - |

### 阶段 5：UI 完善（1-2 周）

| 任务 | 描述 | 文件 |
|------|------|------|
| 5.1 | 滤镜选择面板 | `pages/FilterPanel.ets` |
| 5.2 | 参数调节滑块 | `components/FilterSlider.ets` |
| 5.3 | 性能监控显示 | `components/PerfMonitor.ets` |

---

## 7. 性能考虑

### 7.1 性能目标

| 指标 | 目标值 |
|------|--------|
| 1080p@30fps 处理延迟 | < 33ms/帧 |
| 内存占用 | < 200MB |
| CPU 使用率 | < 60% |

### 7.2 优化策略

1. **零拷贝**：使用 SharedArrayBuffer 避免 ArkTS-C++ 数据拷贝
2. **GPU 加速**：使用 OpenGL/Vulkan 进行图像处理（高级阶段）
3. **算法优化**：
   - 下采样处理（先缩小处理，再放大）
   - ROI 处理（只处理感兴趣区域）
   - 帧跳过（每隔 N 帧处理一次）

### 7.3 性能监控

```cpp
class PerformanceMonitor {
public:
    void StartFrame();
    void EndFrame();
    double GetAverageLatency() const;
    double GetFps() const;

private:
    std::chrono::time_point<std::chrono::high_resolution_clock> start_;
    std::deque<double> latencies_;
};
```

---

## 8. 依赖库

| 库名 | 用途 | 许可证 |
|------|------|--------|
| OpenCV | 图像处理基础 | Apache 2.0 |
| MNN | 神经网络推理 | Apache 2.0 |
| NCNN | 神经网络推理 | BSD 3-Clause |
| libyuv | YUV 转换 | BSD 3-Clause |

---

## 9. 风险与挑战

| 风险 | 影响 | 缓解措施 |
|------|------|----------|
| NAPI 调用开销大 | 高帧率时性能下降 | 批量处理、异步化 |
| C++ 调试困难 | 开发效率低 | 充分日志、单元测试 |
| 内存泄漏风险 | 应用崩溃 | RAII、智能指针 |
| 兼容性问题 | 部分设备不支持 | 降级方案 |

---

## 10. 附录

### A. 文件结构

```
entry/src/main/
├── ets/
│   ├── sdk/
│   │   └── FrameBufferManager.ets      (新增)
│   └── viewmodel/
│       └── FilterViewModel.ets          (新增)
├── cpp/
│   ├── core/
│   │   ├── VideoConverter.cpp/h         (新增)
│   │   └── FrameBuffer.cpp/h            (新增)
│   ├── processor/
│   │   ├── FilterChain.cpp/h            (新增)
│   │   └── filters/
│   │       ├── GrayscaleFilter.cpp/h    (新增)
│   │       ├── BeautyFilter.cpp/h       (新增)
│   │       └── VintageFilter.cpp/h      (新增)
│   ├── algorithm/
│   │   ├── AlgoProcessor.cpp/h          (新增)
│   │   └── FaceDetector.cpp/h           (新增)
│   ├── napi/
│   │   └── camera_napi_binding.cpp      (扩展)
│   └── renderer/
│       └── oh_native_window_surface.cpp (完善)
└── types/
    └── libentry/
        └── index.d.ts                    (扩展)
```

### B. 参考资料

- [HarmonyOS NAPI 开发指南](https://developer.harmonyos.com/cn/docs/documentation/doc-guides-V3/napi-0000001054359994-V3)
- [OHNativeWindow API 文档](https://developer.harmonyos.com/cn/docs/documentation/doc-references-V3/ohnativewindow-0000001054689016-V3)
- [libyuv Google 源码](https://chromium.googlesource.com/libyuv/libyuv/)
