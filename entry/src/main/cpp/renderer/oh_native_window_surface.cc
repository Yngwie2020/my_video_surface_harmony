/**
 * ============================================================================
 * oh_native_window_surface.cpp - OHNativeWindow渲染实现
 * ============================================================================
 *
 * 【新人学习笔记 - C++基础】
 * - ".cpp文件"：实现文件，包含函数的具体代码
 * - ".h文件"：头文件，包含函数声明
 * - 编译时，编译器先看头文件知道有什么函数，再看实现文件了解函数做什么
 *
 * 【Android类比】
 * 类似于Android的JNI实现文件
 * ============================================================================
 */

#include "renderer/oh_native_window_surface.h"
#include <napi/native_api.h>
#include <cstring>
#include <algorithm>

// ============================================================================
// 日志宏定义
// ============================================================================
/**
 * 【新人学习笔记】
 * - "宏"：编译时替换的代码片段
 * - "LOG_TAG"：日志标签，用于过滤日志
 * - "#define"：定义宏的指令
 */
#define LOG_TAG "OHNativeWindowSurface"

// 简单的日志输出（在实际项目中应该使用hilog）
#define LOGI(fmt, ...) printf("[I][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)
#define LOGE(fmt, ...) printf("[E][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)
#define LOGW(fmt, ...) printf("[W][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)

namespace camera_stream {
namespace renderer {

// ============================================================================
// OHNativeWindowSurface 实现
// ============================================================================

// ----------------------------------------------------------------------------
// 构造函数
// ----------------------------------------------------------------------------
/**
 * @brief 构造函数
 *
 * 【新人学习笔记 - 初始化列表】
 * - "初始化列表"：在构造函数体执行前初始化成员变量
 * - 比在构造函数体内赋值更高效
 * - 对于const成员和引用成员，必须使用初始化列表
 *
 * 【初始化列表示例】
 * ```
 * ClassName(int value) : member_(value) {}  // 推荐
 * ClassName(int value) { member_ = value; } // 不推荐
 * ```
 *
 * 【成员初始化顺序】
 * 按照成员声明顺序初始化，不是初始化列表的顺序！
 */
OHNativeWindowSurface::OHNativeWindowSurface(const std::string& surfaceId, napi_env env)
    : surface_id_(surfaceId)
    , env_(env)
    , native_window_(nullptr)
    , config_()
    , initialized_(false)
    , running_(false)
    , mutex_()
    , last_error_() {
    LOGI("OHNativeWindowSurface constructed with surfaceId: %s", surfaceId.c_str());
}

// ----------------------------------------------------------------------------
// 析构函数
// ----------------------------------------------------------------------------
/**
 * @brief 析构函数
 *
 * 【设计原则：RAII (Resource Acquisition Is Initialization)】
 * - 资源在构造时获取
 * - 资源在析构时释放
 * - 即使发生异常，析构函数也会被调用
 *
 * 【新人学习笔记】
 * - 析构函数在对象销毁时自动调用
 * - 不需要手动调用
 * - 用于清理资源（释放内存、关闭文件等）
 */
OHNativeWindowSurface::~OHNativeWindowSurface() {
    LOGI("OHNativeWindowSurface destroying...");
    Release();
}

// ----------------------------------------------------------------------------
// Initialize - 初始化Surface
// ----------------------------------------------------------------------------
/**
 * @brief 初始化OHNativeWindow
 *
 * 【实现步骤】
 * 1. 验证配置参数
 * 2. 创建OHNativeWindow
 * 3. 配置窗口属性
 * 4. 分配缓冲区
 * 5. 设置初始化标志
 *
 * 【设计原则：防御式编程】
 * - 每步都检查返回值
 * - 失败时清理已分配的资源
 */
bool OHNativeWindowSurface::Initialize(const core::VideoConfig& config) {
    // =========================================================================
    // 步骤1: 验证配置
    // =========================================================================
    /**
     * 【设计原则：无环依赖原则 ADP】
     * 使用VideoConfig的IsValid方法进行验证
     * 验证逻辑内聚在配置对象中
     */
    if (!config.IsValid()) {
        last_error_ = "Invalid video config";
        LOGE("Initialize failed: %s", last_error_.c_str());
        return false;
    }

    // =========================================================================
    // 步骤2: 线程安全地更新状态
    // =========================================================================
    /**
     * 【设计原则：线程安全】
     * 使用lock_guard管理mutex，自动加锁解锁
     *
     * 【新人学习笔记】
     * - "mutex"：互斥锁，保证同一时间只有一个线程访问
     * - "lock_guard"：RAII风格的锁，构造时加锁，析构时解锁
     * - "std::lock_guard<std::mutex>"：自动管理锁的生命周期
     *
     * 【为什么需要锁？】
     * RenderFrame可能从另一个线程调用
     * 如果不加锁，可能出现数据竞争
     */
    std::lock_guard<std::mutex> lock(mutex_);

    // 如果已经初始化，先释放旧资源
    /**
     * 【设计原则：幂等性】
     * 可以多次调用Initialize，每次都重新初始化
     */
    if (initialized_.load()) {
        LOGW("Already initialized, releasing old resources...");
        Release();
    }

    // 保存配置
    config_ = config;

    // =========================================================================
    // 步骤3: 创建NativeWindow
    // =========================================================================
    /**
     * 【条件编译】
     * 根据是否有OHNativeWindow SDK选择不同的实现
     * 这样可以在没有完整SDK时编译通过
     */
#ifdef HAS_NATIVE_WINDOW
    if (!CreateNativeWindow()) {
        last_error_ = "Failed to create native window";
        LOGE("Initialize failed: %s", last_error_.c_str());
        return false;
    }

    if (!ConfigureWindow()) {
        last_error_ = "Failed to configure window";
        LOGE("Initialize failed: %s", last_error_.c_str());
        Release();
        return false;
    }

    if (!AllocateBuffers()) {
        last_error_ = "Failed to allocate buffers";
        LOGE("Initialize failed: %s", last_error_.c_str());
        Release();
        return false;
    }
#else
    // 模拟模式：没有OHNativeWindow SDK
    LOGW("NO NativeWindow SDK, using mock mode");
    native_window_ = reinterpret_cast<void*>(0x1);  // 设置为非空，表示已创建
#endif

    // =========================================================================
    // 步骤4: 设置状态标志
    // =========================================================================
    initialized_.store(true);
    running_.store(true);

    LOGI("Initialize succeeded: %dx%d @ %d fps, format=%d",
         config_.width, config_.height, config_.fps,
         static_cast<int>(config_.format));

    return true;
}

// ----------------------------------------------------------------------------
// RenderFrame - 渲染一帧数据
// ----------------------------------------------------------------------------
/**
 * @brief 渲染一帧视频数据
 *
 * 【实现步骤】
 * 1. 检查初始化状态
 * 2. 检查运行状态
 * 3. 请求缓冲区
 * 4. 拷贝数据（处理stride）
 * 5. 提交缓冲区
 *
 * 【性能优化】
 * - 避免不必要的内存拷贝
 * - 正确处理stride（内存对齐）
 * - 使用硬件加速（如果可用）
 */
bool OHNativeWindowSurface::RenderFrame(const uint8_t* data, int width, int height, int64_t timestamp) {
    // 抑制未使用参数警告（timestamp暂未使用，预留用于未来扩展）
    (void)timestamp;

    // =========================================================================
    // 步骤1: 快速检查状态
    // =========================================================================
    /**
     * 【设计原则：快速失败 (Fail Fast)】
     * 在函数开始就检查所有前提条件
     * 避免在无效状态下继续执行
     */
    if (!initialized_.load() || !running_.load()) {
        LOGW("RenderFrame called but not initialized or not running");
        return false;
    }

    // 验证数据指针
    if (data == nullptr) {
        last_error_ = "Null data pointer";
        LOGE("RenderFrame failed: %s", last_error_.c_str());
        return false;
    }

    // 验证尺寸
    if (width != config_.width || height != config_.height) {
        last_error_ = "Size mismatch";
        LOGE("RenderFrame failed: %s (expected %dx%d, got %dx%d)",
             last_error_.c_str(), config_.width, config_.height, width, height);
        return false;
    }

#ifdef HAS_NATIVE_WINDOW
    // =========================================================================
    // 步骤2: 请求缓冲区
    // =========================================================================
    /**
     * 【新人学习笔记 - 缓冲区队列】
     * OHNativeWindow使用缓冲区队列进行高效渲染
     * - 请求空闲缓冲区
     * - 填充数据
     * - 提交显示
     * - 缓冲区自动循环使用
     *
     * 【Android类比】
     * 类似于Surface的lockBuffer/unlockAndPost
     */

    // TODO: 实际的OHNativeWindow缓冲区操作
    // 这里需要调用OH_NativeWindow_NativeWindowRequestBuffer等API

    // 模拟渲染：只是记录日志
    LOGI("RenderFrame: %dx%d, timestamp=%lld", width, height, timestamp);
#else
    // 模拟模式
    LOGI("RenderFrame (mock): %dx%d", width, height);
#endif

    return true;
}

// ----------------------------------------------------------------------------
// Stop - 停止渲染
// ----------------------------------------------------------------------------
/**
 * @brief 停止渲染
 *
 * 【设计原则：幂等性】
 * 可以多次调用，不会产生副作用
 */
void OHNativeWindowSurface::Stop() {
    LOGI("Stop called");
    running_.store(false);
}

// ----------------------------------------------------------------------------
// Release - 释放资源
// ----------------------------------------------------------------------------
/**
 * @brief 释放所有资源
 *
 * 【设计原则：RAII】
 * 即使不手动调用Release，析构函数也会释放资源
 * 但显式调用可以更早释放资源
 */
void OHNativeWindowSurface::Release() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!initialized_.load()) {
        return;  // 已经释放，直接返回
    }

    LOGI("Releasing resources...");

    // 停止渲染
    running_.store(false);

#ifdef HAS_NATIVE_WINDOW
    // 释放NativeWindow
    if (native_window_ != nullptr) {
        // TODO: 调用OH_NativeWindow_DestroyNativeWindow
        native_window_ = nullptr;
    }
#endif

    // 清空状态
    initialized_.store(false);
    surface_id_.clear();

    LOGI("Resources released");
}

// ----------------------------------------------------------------------------
// IsInitialized - 检查初始化状态
// ----------------------------------------------------------------------------
/**
 * @brief 检查是否已初始化
 *
 * 【设计原则：线程安全】
 * 使用atomic_load保证线程安全
 */
bool OHNativeWindowSurface::IsInitialized() const {
    return initialized_.load();
}

// ----------------------------------------------------------------------------
// GetWidth - 获取宽度
// ----------------------------------------------------------------------------
int OHNativeWindowSurface::GetWidth() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return config_.width;
}

// ----------------------------------------------------------------------------
// GetHeight - 获取高度
// ----------------------------------------------------------------------------
int OHNativeWindowSurface::GetHeight() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return config_.height;
}

// ----------------------------------------------------------------------------
// GetLastError - 获取最后的错误信息
// ----------------------------------------------------------------------------
std::string OHNativeWindowSurface::GetLastError() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return last_error_;
}

// ----------------------------------------------------------------------------
// CreateNativeWindow - 创建OHNativeWindow
// ----------------------------------------------------------------------------
/**
 * @brief 从surfaceId创建OHNativeWindow
 *
 * 【新人学习笔记】
 * surfaceId是XComponent的唯一标识
 * 通过它可以获取对应的OHNativeWindow
 */
bool OHNativeWindowSurface::CreateNativeWindow() {
#ifdef HAS_NATIVE_WINDOW
    // TODO: 实际的OHNativeWindow创建代码
    // 需要调用OH_NativeWindow_CreateNativeWindowFromSurfaceId等API
    LOGW("CreateNativeWindow: TODO - implement actual native window creation");
    return true;
#else
    LOGW("CreateNativeWindow: mock mode, no actual window created");
    native_window_ = reinterpret_cast<void*>(0x1);
    return true;
#endif
}

// ----------------------------------------------------------------------------
// ConfigureWindow - 配置窗口属性
// ----------------------------------------------------------------------------
bool OHNativeWindowSurface::ConfigureWindow() {
#ifdef HAS_NATIVE_WINDOW
    // TODO: 设置像素格式、大小等属性
    LOGW("ConfigureWindow: TODO - implement window configuration");
#endif
    return true;
}

// ----------------------------------------------------------------------------
// AllocateBuffers - 分配缓冲区
// ----------------------------------------------------------------------------
bool OHNativeWindowSurface::AllocateBuffers() {
#ifdef HAS_NATIVE_WINDOW
    // TODO: 分配图形缓冲区
    LOGW("AllocateBuffers: TODO - implement buffer allocation");
#endif
    return true;
}

// ----------------------------------------------------------------------------
// CopyDataWithStride - 拷贝数据并处理stride
// ----------------------------------------------------------------------------
/**
 * @brief 拷贝数据，正确处理内存对齐
 *
 * 【新人学习笔记 - Stride】
 * - "stride"：每行占用的字节数
 * - 为了性能对齐，stride可能大于 width * bytes_per_pixel
 * - 例如：width=640, RGBA格式，stride可能是2560或2564
 *
 * 【为什么需要处理stride？】
 * 如果不处理stride，图像会扭曲或出现花屏
 *
 * 【拷贝示例】
 * ```
 * 源数据: [row0][row1][row2]...  stride_src=2564
 * 目标:  [row0][row1][row2]...  stride_dst=2560
 *
 * 必须逐行拷贝，不能一次性memcpy
 * ```
 */
void OHNativeWindowSurface::CopyDataWithStride(uint8_t* dst, const uint8_t* src,
                                               int dstStride, int srcStride,
                                               int width, int height) {
    /**
     * 【设计原则：防御式编程】
     * 检查所有指针和参数
     */
    if (dst == nullptr || src == nullptr) {
        return;
    }

    // 计算每行的实际数据大小（像素数 * 字节数）
    const int bytesPerPixel = 4;  // RGBA格式
    const int rowSize = width * bytesPerPixel;

    /**
     * 【新人学习笔记】
     * - 逐行拷贝数据
     * - 每行跳过stride的padding部分
     */
    for (int y = 0; y < height; ++y) {
        const uint8_t* srcRow = src + y * srcStride;
        uint8_t* dstRow = dst + y * dstStride;

        // 拷贝一行数据
        /**
         * 【新人学习笔记】
         * - memcpy：内存拷贝函数
         * - 参数：目标地址、源地址、大小
         * - 比逐字节拷贝快得多
         */
        std::memcpy(dstRow, srcRow, rowSize);
    }
}

// ============================================================================
// MockSurface 实现
// ============================================================================

MockSurface::MockSurface()
    : config_()
    , initialized_(false)
    , running_(false)
    , frame_count_(0)
    , mutex_()
    , last_error_() {
    LOGI("MockSurface created");
}

MockSurface::~MockSurface() {
    Release();
}

bool MockSurface::Initialize(const core::VideoConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!config.IsValid()) {
        return false;
    }

    config_ = config;
    initialized_.store(true);
    running_.store(true);
    frame_count_.store(0);

    LOGI("MockSurface initialized: %dx%d @ %d fps",
         config.width, config.height, config.fps);
    return true;
}

bool MockSurface::RenderFrame(const uint8_t* data, int width, int height, int64_t timestamp) {
    // 抑制未使用参数警告（模拟渲染不需要实际数据）
    (void)data;
    (void)width;
    (void)height;
    (void)timestamp;

    if (!initialized_.load() || !running_.load()) {
        return false;
    }

    // 模拟渲染：只是增加帧计数
    frame_count_.fetch_add(1);

    return true;
}

void MockSurface::Stop() {
    running_.store(false);
}

void MockSurface::Release() {
    std::lock_guard<std::mutex> lock(mutex_);
    initialized_.store(false);
    running_.store(false);
    frame_count_.store(0);
}

bool MockSurface::IsInitialized() const {
    return initialized_.load();
}

int MockSurface::GetWidth() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return config_.width;
}

int MockSurface::GetHeight() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return config_.height;
}

std::string MockSurface::GetLastError() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return last_error_;
}

} // namespace renderer
} // namespace camera_stream
