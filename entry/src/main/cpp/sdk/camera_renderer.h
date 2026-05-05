/**
 * ============================================================================
 * camera_renderer.h - 相机渲染器（核心业务逻辑）
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义了相机渲染的核心业务逻辑类
 * 它是连接UI层和底层渲染的桥梁
 *
 * 【设计原则应用】
 * 1. 【单一职责原则 SRP】
 *    - 只负责渲染器的生命周期管理
 *    - 不包含UI逻辑、不包含相机采集逻辑
 *
 * 2. 【依赖倒置原则 DIP】
 *    - 依赖ICameraSurface抽象接口
 *    - 不依赖具体的渲染实现
 *
 * 3. 【接口隔离原则 ISP】
 *    - 只暴露必要的方法给外部
 *    - 隐藏内部实现细节
 *
 * 4. 【开放封闭原则 OCP】
 *    - 对扩展开放：可以添加新的渲染模式
 *    - 对修改封闭：添加新功能不需要修改现有代码
 *
 * 5. 【迪米特法则 LoD】
 *    - 最少知识原则
 *    - 只与直接依赖的类通信
 *
 * 【Android类比】
 * 类似于Android的CameraPreview类，管理预览的生命周期
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_CAMERA_RENDERER_H
#define CAMERA_STREAM_CAMERA_RENDERER_H

#include "core/icamera_surface.h"
#include "core/video_config.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <string>

namespace camera_stream {
namespace sdk {

// ============================================================================
// 渲染器状态枚举
// ============================================================================
/**
 * @brief 渲染器状态
 *
 * 【设计原则：无环依赖原则 ADP】
 * 使用枚举代替魔法数字，提高代码可读性
 *
 * 【新人学习笔记】
 * - "枚举类"：C++11强类型枚举
 * - "enum class" vs "enum"：前者不会隐式转换为int
 * - 例如：State::kInitialized 而不是 kInitialized（0）
 */
enum class RendererState : int32_t {
    /**
     * 未初始化状态
     *
     * 【新人学习笔记】
     * 这是初始状态，渲染器创建后的默认状态
     */
    kIdle = 0,

    /**
     * 已初始化（Surface已设置）
     */
    kInitialized = 1,

    /**
     * 正在渲染
     */
    kRendering = 2,

    /**
     * 已停止
     */
    kStopped = 3,

    /**
     * 错误状态
     */
    kError = 4
};

// ============================================================================
// 相机渲染器类
// ============================================================================
/**
 * @brief 相机渲染器
 *
 * 【设计模式】门面模式 (Facade Pattern)
 * - 为复杂的渲染子系统提供简单的接口
 * - 隐藏Surface创建、配置等细节
 *
 * 【设计模式】单例模式 (Singleton Pattern)
 * - 全局唯一的渲染器实例
 * - 管理共享的渲染资源
 *
 * 【线程安全保证】
 * - 所有公共方法都是线程安全的
 * - 使用mutex保护内部状态
 * - 使用atomic保证状态变量的原子性
 *
 * 【新人学习笔记】
 * - "单例"：全局只有一个实例
 * - "线程安全"：多个线程同时调用不会出错
 * - "门面模式"：提供简单接口，隐藏复杂实现
 */
class CameraRenderer {
public:
    // =========================================================================
    // 构造和析构
    // =========================================================================

    /**
     * @brief 构造函数
     *
     * 【设计原则：依赖注入】
     * 通过构造函数注入SurfaceFactory
     * 便于测试和替换实现
     *
     * @param factory Surface工厂（可以为nullptr，使用默认工厂）
     */
    explicit CameraRenderer(core::SurfaceFactoryPtr factory = nullptr);

    /**
     * @brief 析构函数
     *
     * 【RAII原则】
     * 自动释放所有资源
     */
    ~CameraRenderer();

    // =========================================================================
    // 禁止拷贝和移动
    // =========================================================================
    /**
     * 【设计原则】
     * 单例不应该被拷贝或移动
     * 使用"= delete"禁止这些操作
     */
    CameraRenderer(const CameraRenderer&) = delete;
    CameraRenderer& operator=(const CameraRenderer&) = delete;
    CameraRenderer(CameraRenderer&&) = delete;
    CameraRenderer& operator=(CameraRenderer&&) = delete;

    // =========================================================================
    // 核心方法 - Surface管理
    // =========================================================================

    /**
     * @brief 设置渲染Surface
     *
     * 【设计原则：依赖倒置 DIP】
     * 接受surfaceId字符串，内部通过工厂创建ICameraSurface
     * 高层模块不依赖具体的Surface实现
     *
     * 【调用时机】
     * 在XComponent的onLoad回调中调用
     *
     * @param surfaceId XComponent的surfaceId
     * @param env NAPI环境
     * @return true 成功，false 失败
     *
     * 【Android类比】
     * 类似于设置SurfaceHolder：
     * ```java
     * public void setSurface(SurfaceHolder holder) {
     *     this.holder = holder;
     * }
     * ```
     */
    bool SetSurface(const std::string& surfaceId, napi_env env);

    /**
     * @brief 启动渲染
     *
     * 【设计原则：单一职责 SRP】
     * - 根据配置初始化Surface
     * - 不包含相机采集逻辑
     * - 只负责准备渲染环境
     *
     * 【调用时机】
     * 在setSurface成功后调用
     *
     * @param config 视频配置
     * @return true 成功，false 失败
     *
     * 【Android类比】
     * 类似于启动预览：
     * ```java
     * public void startPreview() {
     *     holder.addCallback(callback);
     * }
     * ```
     */
    bool StartRender(const core::VideoConfig& config);

    /**
     * @brief 渲染一帧数据
     *
     * 【设计原则：接口隔离 ISP】
     * - 只提供简单的渲染接口
     * - 不暴露内部缓冲区管理细节
     *
     * 【线程安全】
     * 可从任意线程调用（相机回调线程）
     *
     * @param data 图像数据（RGBA格式）
     * @param width 宽度
     * @param height 高度
     * @param timestamp 时间戳（微秒）
     * @return true 成功，false 失败
     */
    bool RenderFrame(const uint8_t* data, int width, int height, int64_t timestamp);

    /**
     * @brief 停止渲染
     *
     * 【设计原则：幂等性】
     * 可以多次调用，不会产生副作用
     *
     * 【调用时机】
     * - 页面销毁时
     * - 暂停预览时
     */
    void StopRender();

    /**
     * @brief 释放Surface资源
     *
     * 【设计原则：RAII】
     * 虽然析构函数也会释放，但显式调用可以更早释放资源
     *
     * 【调用时机】
     * - XComponent的onDestroy回调中
     * - 页面销毁时
     */
    void ReleaseSurface();

    // =========================================================================
    // 状态查询方法
    // =========================================================================

    /**
     * @brief 获取当前状态
     *
     * @return 渲染器状态
     */
    RendererState GetState() const;

    /**
     * @brief 获取状态字符串（用于日志）
     *
     * @return 状态描述字符串
     */
    std::string GetStateString() const;

    /**
     * @brief 检查是否正在渲染
     *
     * @return true 正在渲染，false 未渲染
     */
    bool IsRendering() const;

    /**
     * @brief 获取最后一次错误信息
     *
     * @return 错误信息字符串
     */
    std::string GetLastError() const;

    /**
     * @brief 获取当前配置
     *
     * @return 视频配置
     */
    core::VideoConfig GetConfig() const;

private:
    // =========================================================================
    // 内部辅助方法
    // =========================================================================

    /**
     * @brief 更新状态
     *
     * @param newState 新状态
     */
    void SetState(RendererState newState);

    /**
     * @brief 设置错误信息
     *
     * @param error 错误信息
     */
    void SetError(const std::string& error);

    // =========================================================================
    // 成员变量
    // =========================================================================

    /**
     * @brief Surface工厂
     *
     * 【设计原则：依赖倒置 DIP】
     * 依赖工厂接口，不依赖具体实现
     * 便于测试和替换
     */
    core::SurfaceFactoryPtr factory_;

    /**
     * @brief 当前的Surface
     *
     * 【设计原则：组合优于继承】
     * 使用组合（持有Surface指针）而非继承
     * 更灵活，易于替换
     */
    core::CameraSurfacePtr surface_;

    /**
     * @brief 当前视频配置
     */
    core::VideoConfig config_;

    /**
     * @brief 当前状态
     *
     * 【设计原则：线程安全】
     * 使用atomic保证多线程访问的原子性
     */
    std::atomic<RendererState> state_;

    /**
     * @brief 互斥锁
     *
     * 【新人学习笔记】
     * mutable表示可以在const方法中修改
     * 用于保护所有成员变量的访问
     */
    mutable std::mutex mutex_;

    /**
     * @brief 最后一次错误信息
     */
    mutable std::string last_error_;

    /**
     * @brief NAPI环境（用于surface创建）
     */
    napi_env env_;

    /**
     * @brief surfaceId（用于识别XComponent）
     */
    std::string surface_id_;
};

// ============================================================================
// 全局单例访问
// ============================================================================
/**
 * @brief 获取全局渲染器实例
 *
 * 【设计模式】单例模式 (Singleton Pattern)
 * - 全局唯一的渲染器
 * - 延迟初始化（第一次使用时创建）
 * - 线程安全（C++11保证静态局部变量初始化的线程安全）
 *
 * 【新人学习笔记】
 * - "单例"：全局只有一个实例
 * - "延迟初始化"：第一次使用时才创建
 * - "线程安全"：多个线程同时调用也不会创建多个实例
 *
 * 【为什么需要单例？】
 * - NAPI是无状态的C函数，需要通过单例保持状态
 * - 整个应用只需要一个渲染器
 *
 * @return 渲染器引用
 */
CameraRenderer& GetGlobalRenderer();

} // namespace sdk
} // namespace camera_stream

#endif // CAMERA_STREAM_CAMERA_RENDERER_H
