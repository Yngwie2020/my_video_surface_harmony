/**
 * ============================================================================
 * IFilter.h - 滤镜接口
 * ============================================================================
 *
 * 【设计原则：依赖倒置原则 DIP】
 * - FilterChain 依赖此抽象接口
 * - 具体滤镜（GrayscaleFilter, BeautyFilter 等）实现此接口
 * - 接口稳定，实现可扩展
 *
 * 【设计原则：接口隔离原则 ISP】
 * - 只定义滤镜相关的方法
 * - 继承 IFrameProcessor 获得基础处理能力
 * - 添加滤镜特定的启用/禁用功能
 *
 * 【设计模式：装饰器模式变体】
 * - 滤镜可以串联执行
 * - 每个滤镜独立处理帧数据
 * - 原地修改或生成新帧
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_IFILTER_H
#define CAMERA_STREAM_IFILTER_H

#include "../core/i_frame_processor.h"
#include <string>
#include <vector>
#include <atomic>
#include <cstdint>

namespace camera_stream {
namespace processor {

// 导入核心类型
using core::FrameData;
using core::ProcessResult;
using core::IFrameProcessor;

// ============================================================================
// 滤镜接口
// ============================================================================
/**
 * @brief 滤镜接口
 *
 * 【设计模式：策略模式 + 装饰器模式】
 * - 继承 IFrameProcessor 获得处理能力
 * - 添加启用/禁用状态管理
 * - 支持参数化配置
 *
 * 【使用场景】
 * - 图像滤镜（黑白、复古、美颜等）
 * - 色彩调整（亮度、对比度、饱和度）
 * - 特效处理（模糊、锐化、边缘检测）
 *
 * 【新人学习笔记】
 * - "继承"：子类拥有父类的所有方法
 * - "override"：明确表示重写父类虚函数
 * - C++11 支持 override 关键字，帮助编译器检查错误
 *
 * 【Android 类比】
 * 类似于 Android 的 ColorFilter 或 OpenGL 的 Filter
 */
class IFilter : public core::IFrameProcessor {
public:
    // =========================================================================
    // 析构函数
    // =========================================================================
    /**
     * @brief 虚析构函数
     *
     * 【为什么需要虚析构？】
     * - 通过基类指针删除派生类对象时
     * - 确保调用派生类的析构函数
     */
    virtual ~IFilter() = default;

    // =========================================================================
    // 核心处理方法（继承自 IFrameProcessor）
    // =========================================================================
    /**
     * @brief 处理一帧数据
     *
     * 【实现要点】
     * - 检查 IsEnabled()，禁用时直接跳过
     * - 可以原地处理（input.data == output）
     * - 也可以生成新数据
     *
     * @param input 输入帧数据（RGBA 格式）
     * @param output 输出缓冲区
     * @return ProcessResult 处理结果
     */
    ProcessResult Process(const core::FrameData& input, uint8_t* output) override = 0;

    // =========================================================================
    // 滤镜特定方法
    // =========================================================================
    /**
     * @brief 获取滤镜类型
     *
     * 【用途】
     * - UI 显示滤镜分类
     * - 滤镜管理
     * - 日志分类
     *
     * @return 滤镜类型字符串（如 "color", "effect", "beauty"）
     */
    virtual std::string GetType() const {
        return "generic";
    }

    /**
     * @brief 检查是否启用
     *
     * @return true 启用，false 禁用
     */
    virtual bool IsEnabled() const {
        return enabled_;
    }

    /**
     * @brief 设置启用状态
     *
     * @param enabled true 启用，false 禁用
     */
    virtual void SetEnabled(bool enabled) {
        enabled_ = enabled;
    }

    /**
     * @brief 切换启用状态
     *
     * @return 切换后的状态
     */
    virtual bool Toggle() {
        enabled_ = !enabled_;
        return enabled_;
    }

    // =========================================================================
    // 参数管理
    // =========================================================================
    /**
     * @brief 获取支持的参数列表
     *
     * 【用途】
     * - UI 动态生成参数控制面板
     * - 参数验证
     *
     * @return 参数名列表
     */
    virtual std::vector<std::string> GetSupportedParameters() const {
        return {};
    }

    /**
     * @brief 获取参数信息
     *
     * @param key 参数名
     * @return 参数描述（范围、默认值等）
     */
    virtual std::string GetParameterInfo(const std::string& key) const {
        (void)key;
        return "";
    }

    // =========================================================================
    // 性能相关
    // =========================================================================
    /**
     * @brief 获取处理延迟（微秒）
     *
     * @return 平均处理延迟
     */
    virtual int64_t GetAverageLatencyUs() const {
        return 0;
    }

    /**
     * @brief 重置性能统计
     */
    virtual void ResetPerformanceStats() {
        // 默认空实现
    }

protected:
    /**
     * @brief 受保护的构造函数
     */
    IFilter() : enabled_(true) {}

    /**
     * @brief 受保护的构造函数（带初始状态）
     *
     * @param enabled 初始启用状态
     */
    explicit IFilter(bool enabled) : enabled_(enabled) {}

    /**
     * @brief 启用状态标志
     *
     * 【设计原则】
     * - 使用 atomic 保证线程安全
     * - 允许在多线程环境下安全修改状态
     */
    std::atomic<bool> enabled_{true};

private:
    // 禁止拷贝
    IFilter(const IFilter&) = delete;
    IFilter& operator=(const IFilter&) = delete;
};

// ============================================================================
// 智能指针类型别名
// ============================================================================
using FilterPtr = std::shared_ptr<IFilter>;
using ConstFilterPtr = std::shared_ptr<const IFilter>;

} // namespace processor
} // namespace camera_stream

#endif // CAMERA_STREAM_IFILTER_H
