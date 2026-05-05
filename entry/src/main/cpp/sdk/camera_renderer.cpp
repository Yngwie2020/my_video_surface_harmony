/**
 * ============================================================================
 * camera_renderer.cpp - 相机渲染器实现
 * ============================================================================
 *
 * 【新人学习笔记】
 * 这个文件实现了CameraRenderer类的所有方法
 * 每个方法都有详细的注释，帮助新人理解
 * ============================================================================
 */

#include "sdk/camera_renderer.h"
#include "renderer/oh_native_window_surface.h"
#include <napi/native_api.h>

// ============================================================================
// 日志宏定义
// ============================================================================
#define LOG_TAG "CameraRenderer"
#define LOGI(fmt, ...) printf("[I][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)
#define LOGE(fmt, ...) printf("[E][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)
#define LOGW(fmt, ...) printf("[W][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)

namespace camera_stream {
namespace sdk {

// ============================================================================
// 辅助函数：状态转字符串
// ============================================================================
/**
 * @brief 将状态枚举转换为字符串
 *
 * 【新人学习笔记】
 * - "switch语句"：根据不同的值执行不同的代码
 * - 用于调试和日志输出
 */
static std::string StateToString(RendererState state) {
    switch (state) {
        case RendererState::kIdle:
            return "Idle";
        case RendererState::kInitialized:
            return "Initialized";
        case RendererState::kRendering:
            return "Rendering";
        case RendererState::kStopped:
            return "Stopped";
        case RendererState::kError:
            return "Error";
        default:
            return "Unknown";
    }
}

// ============================================================================
// 构造函数
// ============================================================================
/**
 * @brief 构造函数
 *
 * 【新人学习笔记 - 初始化列表】
 * - 使用初始化列表初始化成员变量
 * - 比在函数体内赋值更高效
 * - 冒号后面是初始化列表
 */
CameraRenderer::CameraRenderer(core::SurfaceFactoryPtr factory)
    : factory_(factory)
    , surface_()
    , config_()
    , state_(RendererState::kIdle)
    , mutex_()
    , last_error_()
    , env_(nullptr)
    , surface_id_() {
    LOGI("CameraRenderer created");

    // 如果没有提供工厂，创建默认工厂
    /**
     * 【设计原则：依赖注入】
     * 允许外部注入工厂，便于测试
     * 如果没有提供，使用默认实现
     */
    if (!factory_) {
        // TODO: 创建默认工厂
        LOGW("No factory provided, using default");
    }
}

// ============================================================================
// 析构函数
// ============================================================================
/**
 * @brief 析构函数
 *
 * 【设计原则：RAII】
 * 自动释放所有资源
 */
CameraRenderer::~CameraRenderer() {
    LOGI("CameraRenderer destroying...");
    ReleaseSurface();
}

// ============================================================================
// SetSurface - 设置渲染Surface
// ============================================================================
/**
 * @brief 设置渲染Surface
 *
 * 【实现步骤】
 * 1. 验证surfaceId
 * 2. 检查当前状态
 * 3. 释放旧的Surface（如果有）
 * 4. 创建新的Surface
 * 5. 更新状态
 *
 * 【设计原则：防御式编程】
 * - 检查所有输入参数
 * - 检查当前状态是否允许操作
 * - 失败时保持系统一致
 */
bool CameraRenderer::SetSurface(const std::string& surfaceId, napi_env env) {
    LOGI("SetSurface called: %s", surfaceId.c_str());

    // =========================================================================
    // 步骤1: 验证参数
    // =========================================================================
    /**
     * 【新人学习笔记】
     * - "empty()"：检查字符串是否为空
     * - "防御式编程"：先检查参数，防止无效输入
     */
    if (surfaceId.empty()) {
        SetError("SurfaceId is empty");
        SetState(RendererState::kError);
        LOGE("SetSurface failed: %s", last_error_.c_str());
        return false;
    }

    // =========================================================================
    // 步骤2: 线程安全地更新状态
    // =========================================================================
    /**
     * 【设计原则：线程安全】
     * 使用lock_guard自动管理锁的生命周期
     * - 构造时加锁
     * - 析构时解锁
     * - 即使发生异常也会解锁
     *
     * 【新人学习笔记】
     * - "std::lock_guard<std::mutex>"：RAII风格的锁
     * - 不需要手动lock/unlock
     * - 异常安全
     */
    std::lock_guard<std::mutex> lock(mutex_);

    // 保存NAPI环境和surfaceId
    env_ = env;
    surface_id_ = surfaceId;

    // 释放旧的Surface（如果有）
    /**
     * 【设计原则：幂等性】
     * 可以多次调用SetSurface，每次都会释放旧Surface
     */
    if (surface_) {
        LOGW("Releasing old surface before setting new one");
        surface_->Release();
        surface_.reset();
    }

    // =========================================================================
    // 步骤3: 创建新的Surface
    // =========================================================================
    /**
     * 【设计原则：依赖倒置 DIP】
     * 通过工厂接口创建Surface
     * 不依赖具体的Surface实现
     */
    if (factory_) {
        surface_ = factory_->CreateNativeSurface(surfaceId, env);
    } else {
        // 没有工厂时使用模拟Surface
        /**
         * 【新人学习笔记】
         * - "make_shared"：创建shared_ptr智能指针
         * - 比直接用new更安全、更高效
         */
        surface_ = std::make_shared<renderer::MockSurface>();
    }

    if (!surface_) {
        SetError("Failed to create surface");
        SetState(RendererState::kError);
        LOGE("SetSurface failed: %s", last_error_.c_str());
        return false;
    }

    // =========================================================================
    // 步骤4: 更新状态
    // =========================================================================
    SetState(RendererState::kInitialized);
    LOGI("SetSurface succeeded, current state: %s", GetStateString().c_str());

    return true;
}

// ============================================================================
// StartRender - 启动渲染
// ============================================================================
/**
 * @brief 启动渲染
 *
 * 【实现步骤】
 * 1. 检查状态
 * 2. 验证配置
 * 3. 初始化Surface
 * 4. 更新状态
 *
 * 【设计原则：前置条件检查】
 * - 检查Surface是否已设置
 * - 检查配置是否有效
 * - 检查是否已经在渲染
 */
bool CameraRenderer::StartRender(const core::VideoConfig& config) {
    LOGI("StartRender called: %dx%d @ %d fps",
         config.width, config.height, config.fps);

    // =========================================================================
    // 步骤1: 检查状态
    // =========================================================================
    /**
     * 【新人学习笔记】
     * - "load()"：原子读取操作
     * - 保证多线程环境下的数据一致性
     */
    RendererState currentState = state_.load();

    if (currentState == RendererState::kIdle) {
        SetError("Surface not set");
        LOGE("StartRender failed: %s", last_error_.c_str());
        return false;
    }

    if (currentState == RendererState::kRendering) {
        LOGW("Already rendering, ignoring start request");
        return true;  // 幂等性：已经在渲染，返回成功
    }

    // =========================================================================
    // 步骤2: 线程安全地执行操作
    // =========================================================================
    std::lock_guard<std::mutex> lock(mutex_);

    // 再次检查（可能在等待锁时状态已改变）
    currentState = state_.load();
    if (currentState == RendererState::kRendering) {
        LOGW("Already rendering (double-check)");
        return true;
    }

    // 检查Surface是否有效
    if (!surface_) {
        SetError("Surface is null");
        SetState(RendererState::kError);
        LOGE("StartRender failed: %s", last_error_.c_str());
        return false;
    }

    // =========================================================================
    // 步骤3: 验证配置
    // =========================================================================
    /**
     * 【设计原则：无环依赖原则 ADP】
     * 使用VideoConfig的IsValid方法进行验证
     */
    if (!config.IsValid()) {
        SetError("Invalid video config");
        SetState(RendererState::kError);
        LOGE("StartRender failed: %s", last_error_.c_str());
        return false;
    }

    // 保存配置
    config_ = config;

    // =========================================================================
    // 步骤4: 初始化Surface
    // =========================================================================
    if (!surface_->Initialize(config)) {
        SetError("Failed to initialize surface: " + surface_->GetLastError());
        SetState(RendererState::kError);
        LOGE("StartRender failed: %s", last_error_.c_str());
        return false;
    }

    // =========================================================================
    // 步骤5: 更新状态
    // =========================================================================
    SetState(RendererState::kRendering);
    LOGI("StartRender succeeded, current state: %s", GetStateString().c_str());

    return true;
}

// ============================================================================
// RenderFrame - 渲染一帧数据
// ============================================================================
/**
 * @brief 渲染一帧数据
 *
 * 【实现步骤】
 * 1. 快速检查状态（无锁）
 * 2. 检查数据有效性
 * 3. 调用Surface渲染
 *
 * 【性能优化】
 * - 先用无锁的load检查状态，避免频繁加锁
 * - 只有真正需要渲染时才加锁
 */
bool CameraRenderer::RenderFrame(const uint8_t* data, int width, int height, int64_t timestamp) {
    // =========================================================================
    // 步骤1: 快速状态检查（无锁）
    // =========================================================================
    /**
     * 【新人学习笔记 - 性能优化】
     * - 先用load()检查状态
     * - 如果不在渲染状态，直接返回
     * - 避免不必要的加锁开销
     *
     * 【为什么这样优化？】
     * RenderFrame可能被高频调用（每秒30次）
     * 每次都加锁会影响性能
     */
    if (!IsRendering()) {
        return false;
    }

    // =========================================================================
    // 步骤2: 验证数据
    // =========================================================================
    if (data == nullptr) {
        SetError("Null frame data");
        LOGE("RenderFrame failed: %s", last_error_.c_str());
        return false;
    }

    // =========================================================================
    // 步骤3: 调用Surface渲染
    // =========================================================================
    /**
     * 【设计原则：迪米特法则 LoD】
     * 只与直接依赖的Surface通信
     * 不关心Surface内部的实现细节
     */
    if (surface_) {
        return surface_->RenderFrame(data, width, height, timestamp);
    }

    return false;
}

// ============================================================================
// StopRender - 停止渲染
// ============================================================================
/**
 * @brief 停止渲染
 *
 * 【设计原则：幂等性】
 * 可以多次调用，不会产生副作用
 */
void CameraRenderer::StopRender() {
    LOGI("StopRender called");

    // 快速检查
    RendererState currentState = state_.load();
    if (currentState != RendererState::kRendering) {
        LOGW("Not rendering, ignoring stop request");
        return;
    }

    // 线程安全地停止
    std::lock_guard<std::mutex> lock(mutex_);

    // 双重检查
    currentState = state_.load();
    if (currentState != RendererState::kRendering) {
        return;
    }

    // 停止Surface
    if (surface_) {
        surface_->Stop();
    }

    SetState(RendererState::kStopped);
    LOGI("StopRender succeeded, current state: %s", GetStateString().c_str());
}

// ============================================================================
// ReleaseSurface - 释放Surface
// ============================================================================
/**
 * @brief 释放Surface资源
 *
 * 【设计原则：RAII】
 * 显式释放资源，但析构函数也会释放
 * 提供双重保障
 */
void CameraRenderer::ReleaseSurface() {
    LOGI("ReleaseSurface called");

    std::lock_guard<std::mutex> lock(mutex_);

    if (surface_) {
        surface_->Release();
        surface_.reset();
    }

    surface_id_.clear();
    env_ = nullptr;
    SetState(RendererState::kIdle);

    LOGI("ReleaseSurface succeeded, current state: %s", GetStateString().c_str());
}

// ============================================================================
// GetState - 获取当前状态
// ============================================================================
RendererState CameraRenderer::GetState() const {
    /**
     * 【新人学习笔记】
     * - "load()"：原子读取操作
     * - 保证读取到最新的值
     */
    return state_.load();
}

// ============================================================================
// GetStateString - 获取状态字符串
// ============================================================================
std::string CameraRenderer::GetStateString() const {
    return StateToString(GetState());
}

// ============================================================================
// IsRendering - 检查是否正在渲染
// ============================================================================
bool CameraRenderer::IsRendering() const {
    return GetState() == RendererState::kRendering;
}

// ============================================================================
// GetLastError - 获取最后的错误信息
// ============================================================================
std::string CameraRenderer::GetLastError() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return last_error_;
}

// ============================================================================
// GetConfig - 获取当前配置
// ============================================================================
core::VideoConfig CameraRenderer::GetConfig() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return config_;
}

// ============================================================================
// SetState - 设置状态（内部方法）
// ============================================================================
/**
 * @brief 设置状态并记录日志
 *
 * 【新人学习笔记】
 * - "private"：私有方法，只能在类内部调用
 * - 用于封装状态设置的公共逻辑
 */
void CameraRenderer::SetState(RendererState newState) {
    RendererState oldState = state_.exchange(newState);
    LOGI("State changed: %s -> %s",
         StateToString(oldState).c_str(),
         StateToString(newState).c_str());
}

// ============================================================================
// SetError - 设置错误信息（内部方法）
// ============================================================================
void CameraRenderer::SetError(const std::string& error) {
    std::lock_guard<std::mutex> lock(mutex_);
    last_error_ = error;
}

// ============================================================================
// 全局单例访问
// ============================================================================
/**
 * @brief 获取全局渲染器实例
 *
 * 【设计模式：单例模式】
 * - 使用函数静态局部变量
 * - C++11保证线程安全
 * - 延迟初始化
 *
 * 【新人学习笔记】
 * - "static"：静态局部变量
 * - 只在第一次调用时初始化
 * - 之后调用直接返回已创建的实例
 *
 * 【为什么这样实现？】
 * - 比类静态成员更灵活
 * - 自动处理初始化顺序
 * - C++11保证线程安全
 */
CameraRenderer& GetGlobalRenderer() {
    /**
     * 【新人学习笔记】
     * 这个函数创建一个全局唯一的CameraRenderer实例
     *
     * 第一次调用时：
     * 1. 创建CameraRenderer对象
     * 2. 返回引用
     *
     * 后续调用时：
     * 1. 直接返回已创建的引用
     * 2. 不会创建新对象
     *
     * 【线程安全】
     * C++11标准保证静态局部变量的初始化是线程安全的
     * 多个线程同时调用，也只会创建一个对象
     */
    static CameraRenderer renderer;
    return renderer;
}

} // namespace sdk
} // namespace camera_stream
