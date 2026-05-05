/**
 * ============================================================================
 * oh_native_window_surface.h - OHNativeWindow渲染实现
 * ============================================================================
 *
 * 【文件说明】
 * 本文件实现了基于OHNativeWindow的相机预览渲染功能
 * 这是鸿蒙系统原生的高性能渲染方式
 *
 * 【设计原则应用】
 * 1. 【单一职责原则 SRP】
 *    - 只负责OHNativeWindow的渲染
 *    - 不包含相机采集、图像处理等逻辑
 *
 * 2. 【里氏替换原则 LSP】
 *    - 完全实现ICameraSurface接口
 *    - 可以透明替换其他Surface实现
 *
 * 3. 【接口隔离原则 ISP】
 *    - 只使用OHNativeWindow的必要API
 *    - 不暴露OHNativeWindow的内部细节
 *
 * 4. 【依赖倒置原则 DIP】
 *    - 依赖ICameraSurface抽象接口
 *    - 不依赖高层业务逻辑
 *
 * 5. 【开放封闭原则 OCP】
 *    - 对扩展开放：可以继承添加新功能
 *    - 对修改封闭：不需要修改接口
 *
 * 【Android类比】
 * 类似于Android中使用ANativeWindow进行渲染：
 * ```java
 * ANativeWindow* window;
 * ANativeWindow_acquire(window);
 * ANativeWindow_lock(window, &buffer, nullptr);
 * // 渲染数据
 * ANativeWindow_unlockAndPost(window);
 * ANativeWindow_release(window);
 * ```
 *
 * 【新人学习笔记】
 * - "OHNativeWindow"：鸿蒙系统的原生窗口接口
 * - "缓冲区队列"：用于高效传递图像数据
 * - "生产者-消费者模式"：相机生产帧，渲染器消费帧
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_OH_NATIVE_WINDOW_SURFACE_H
#define CAMERA_STREAM_OH_NATIVE_WINDOW_SURFACE_H

#include "core/icamera_surface.h"
#include "core/video_config.h"
#include <atomic>
#include <mutex>
#include <string>

// ============================================================================
// OHNativeWindow相关头文件
// ============================================================================
/**
 * 【设计原则：无环依赖原则 ADP】
 * 使用条件编译，在SDK不完整时也可以编译通过
 */
#ifdef HAS_NATIVE_WINDOW
#include <native_window/external_window.h>
#endif

namespace camera_stream {
namespace renderer {

// ============================================================================
// OHNativeWindowSurface - OHNativeWindow渲染实现类
// ============================================================================
/**
 * @brief OHNativeWindow渲染实现
 *
 * 【设计模式】策略模式的具体实现
 * 实现ICameraSurface接口，使用OHNativeWindow进行渲染
 *
 * 【线程安全保证】
 * - 使用mutex保护内部状态
 * - 使用atomic保证读写原子性
 * - RenderFrame方法可从任意线程调用
 *
 * 【新人学习笔记】
 * - "final关键字"：禁止继承，提高性能
 * - "override关键字"：确保正确重写基类虚函数
 * - "RAII"：资源获取即初始化，析构时自动释放
 */
class OHNativeWindowSurface final : public core::ICameraSurface {
public:
    // =========================================================================
    // 构造和析构
    // =========================================================================

    /**
     * @brief 构造函数
     *
     * @param surfaceId XComponent的surfaceId
     * @param env NAPI环境
     *
     * 【设计原则：依赖注入 DI】
     * 通过构造函数注入依赖，便于测试和解耦
     */
    OHNativeWindowSurface(const std::string& surfaceId, napi_env env);

    /**
     * @brief 析构函数
     *
     * 【RAII原则】
     * 自动释放所有资源
     * 即使发生异常也会正确清理
     */
    ~OHNativeWindowSurface() override;

    // =========================================================================
    // 禁止拷贝和移动（资源唯一性）
    // =========================================================================

    /**
     * @brief 禁止拷贝构造
     *
     * 【设计原则】
     * OHNativeWindow是独占资源，不能共享
     * 使用"= delete"禁止编译器生成拷贝构造
     */
    OHNativeWindowSurface(const OHNativeWindowSurface&) = delete;

    /**
     * @brief 禁止拷贝赋值
     */
    OHNativeWindowSurface& operator=(const OHNativeWindowSurface&) = delete;

    /**
     * @brief 禁止移动构造
     */
    OHNativeWindowSurface(OHNativeWindowSurface&&) = delete;

    /**
     * @brief 禁止移动赋值
     */
    OHNativeWindowSurface& operator=(OHNativeWindowSurface&&) = delete;

    // =========================================================================
    // ICameraSurface接口实现
    // =========================================================================

    /**
     * @brief 初始化Surface
     *
     * 【实现说明】
     * 1. 根据surfaceId创建OHNativeWindow
     * 2. 设置像素格式
     * 3. 设置缓冲区大小
     * 4. 分配图形缓冲区
     *
     * @param config 视频配置
     * @return true 成功，false 失败
     */
    bool Initialize(const core::VideoConfig& config) override;

    /**
     * @brief 渲染一帧数据
     *
     * 【实现说明】
     * 1. 请求空闲缓冲区
     * 2. 将数据拷贝到缓冲区
     * 3. 提交缓冲区显示
     *
     * 【性能优化】
     * - 使用零拷贝（如果可能）
     * - 处理stride（内存对齐）
     * - 支持硬件加速
     *
     * @param data 图像数据（RGBA格式）
     * @param width 宽度
     * @param height 高度
     * @param timestamp 时间戳
     * @return true 成功，false 失败
     */
    bool RenderFrame(const uint8_t* data, int width, int height, int64_t timestamp) override;

    /**
     * @brief 停止渲染
     *
     * 【实现说明】
     * 设置停止标志，等待渲染线程退出
     */
    void Stop() override;

    /**
     * @brief 释放资源
     *
     * 【实现说明】
     * 1. 停止渲染
     * 2. 释放OHNativeWindow
     * 3. 清空缓冲区
     */
    void Release() override;

    /**
     * @brief 检查是否已初始化
     *
     * @return true 已初始化，false 未初始化
     */
    bool IsInitialized() const override;

    /**
     * @brief 获取宽度
     *
     * @return 宽度
     */
    int GetWidth() const override;

    /**
     * @brief 获取高度
     *
     * @return 高度
     */
    int GetHeight() const override;

    // =========================================================================
    // 扩展方法 - OHNativeWindow特有功能
    // =========================================================================

    /**
     * @brief 获取最后一次错误信息
     *
     * @return 错误信息字符串
     */
    std::string GetLastError() const override;

private:
    // =========================================================================
    // 内部辅助方法
    // =========================================================================

    /**
     * @brief 从surfaceId创建OHNativeWindow
     *
     * 【新人学习笔记】
     * - "surfaceId"：XComponent的ID，用于定位窗口
     * - "OHNativeWindow"：鸿蒙原生窗口对象
     *
     * @return true 成功，false 失败
     */
    bool CreateNativeWindow();

    /**
     * @brief 设置窗口属性
     *
     * 【设置内容】
     * - 像素格式
     * - 缓冲区大小
     * - 宽度和高度
     *
     * @return true 成功，false 失败
     */
    bool ConfigureWindow();

    /**
     * @brief 分配图形缓冲区
     *
     * @return true 成功，false 失败
     */
    bool AllocateBuffers();

    /**
     * @brief 拷贝数据到缓冲区，处理stride
     *
     * 【新人学习笔记】
     * - "stride"：每行字节数，可能有内存对齐
     * - 例如：宽度640像素，stride可能是640*4=2560，也可能是2564（对齐）
     *
     * @param dst 目标缓冲区
     * @param src 源数据
     * @param dstStride 目标stride
     * @param srcStride 源stride
     * @param width 宽度
     * @param height 高度
     */
    void CopyDataWithStride(uint8_t* dst, const uint8_t* src,
                           int dstStride, int srcStride,
                           int width, int height);

    // =========================================================================
    // 成员变量
    // =========================================================================

    /**
     * @brief surfaceId
     *
     * 【设计原则：封装】
     * 私有成员，外部无法直接修改
     */
    std::string surface_id_;

    /**
     * @brief NAPI环境
     *
     * 【新人学习笔记】
     * NAPI环境指针，用于NAPI相关操作
     * 只在模块生命周期内有效
     *
     * 【设计原则】
     * 保留用于未来OHNativeWindow集成
     */
    [[maybe_unused]] napi_env env_;

    /**
     * @brief OHNativeWindow指针
     *
     * 【设计原则：资源管理】
     * 使用原始指针，但在析构函数中释放
     * 在完整SDK中应该使用OHNativeWindow*
     */
    void* native_window_;

    /**
     * @brief 视频配置
     */
    core::VideoConfig config_;

    /**
     * @brief 初始化状态标志
     *
     * 【设计原则】使用atomic保证线程安全
     */
    std::atomic<bool> initialized_;

    /**
     * @brief 运行状态标志
     */
    std::atomic<bool> running_;

    /**
     * @brief 互斥锁
     *
     * 【设计原则：线程安全】
     * 保护所有成员变量的访问
     */
    mutable std::mutex mutex_;

    /**
     * @brief 最后一次错误信息
     */
    mutable std::string last_error_;
};

// ============================================================================
// MockSurface - 模拟渲染实现（用于测试）
// ============================================================================
/**
 * @brief 模拟渲染Surface
 *
 * 【设计原则】
 * - 用于单元测试和演示
 * - 实现相同接口，可以透明替换
 *
 * 【使用场景】
 * - 在没有OHNativeWindow SDK的环境测试
 * - 演示基本流程
 */
class MockSurface final : public core::ICameraSurface {
public:
    MockSurface();
    ~MockSurface() override;

    bool Initialize(const core::VideoConfig& config) override;
    bool RenderFrame(const uint8_t* data, int width, int height, int64_t timestamp) override;
    void Stop() override;
    void Release() override;
    bool IsInitialized() const override;
    int GetWidth() const override;
    int GetHeight() const override;
    std::string GetLastError() const override;

    /**
     * @brief 获取渲染帧数
     *
     * @return 已渲染的帧数
     */
    int GetFrameCount() const { return frame_count_; }

private:
    core::VideoConfig config_;
    std::atomic<bool> initialized_;
    std::atomic<bool> running_;
    std::atomic<int> frame_count_;
    mutable std::mutex mutex_;
    mutable std::string last_error_;  // 最后一次错误信息
};

} // namespace renderer
} // namespace camera_stream

#endif // CAMERA_STREAM_OH_NATIVE_WINDOW_SURFACE_H
