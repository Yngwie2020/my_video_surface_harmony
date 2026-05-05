/**
 * ============================================================================
 * FilterChain.h - 滤镜链处理器
 * ============================================================================
 *
 * 【设计原则：单一职责原则 SRP】
 * - 只负责滤镜的串联执行管理
 * - 不包含具体的滤镜实现
 *
 * 【设计原则：依赖倒置原则 DIP】
 * - 依赖 IFilter 接口
 * - 不依赖具体的滤镜实现
 *
 * 【设计原则：开闭原则 OCP】
 * - 对扩展开放：可以添加新滤镜
 * - 对修改封闭：添加滤镜不需要修改现有代码
 *
 * 【设计模式：责任链模式 Chain of Responsibility】
 * - 滤镜按顺序执行
 * - 每个滤镜处理帧后传递给下一个
 * - 支持动态添加/移除滤镜
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_FILTER_CHAIN_H
#define CAMERA_STREAM_FILTER_CHAIN_H

#include "../core/i_frame_processor.h"
#include "i_filter.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <memory>
#include <atomic>

namespace camera_stream {
namespace processor {

// 导入核心类型
using core::FrameData;
using core::ProcessResult;
using core::IFrameProcessor;

// ============================================================================
// 滤镜链配置
// ============================================================================
/**
 * @brief 滤镜链配置
 */
struct FilterChainConfig {
    /** 是否跳过禁用的滤镜 */
    bool skipDisabled;

    /** 是否在处理失败时停止 */
    bool stopOnError;

    /** 最大处理时间（毫秒，0=无限制） */
    int maxProcessingTimeMs;

    /**
     * @brief 默认配置
     */
    static FilterChainConfig Default() {
        return FilterChainConfig{
            true,   // skipDisabled
            false,  // continue on error
            0       // no time limit
        };
    }
};

// ============================================================================
// 滤镜链
// ============================================================================
/**
 * @brief 滤镜链处理器
 *
 * 【设计模式：责任链模式 + 复合模式 Composite】
 * - 管理多个滤镜
 * - 按顺序执行
 * - 支持动态配置
 *
 * 【线程安全】
 * - AddFilter/RemoveFilter 需要外部同步
 * - Process 方法是线程安全的
 *
 * 【使用示例】
 * ```cpp
 * auto chain = FilterChain::Create();
 * chain->AddFilter(std::make_shared<GrayscaleFilter>());
 * chain->AddFilter(std::make_shared<BeautyFilter>());
 *
 * FrameData input = ...;
 * uint8_t output[width * height * 4];
 * chain->Process(input, output);
 * ```
 */
class FilterChain : public IFrameProcessor {
public:
    // =========================================================================
    // 工厂方法
    // =========================================================================
    /**
     * @brief 创建滤镜链
     */
    static std::shared_ptr<FilterChain> Create(const FilterChainConfig& config = FilterChainConfig::Default());

    // =========================================================================
    // 滤镜管理
    // =========================================================================
    /**
     * @brief 添加滤镜
     *
     * @param filter 滤镜智能指针
     */
    void AddFilter(FilterPtr filter);

    /**
     * @brief 移除滤镜
     *
     * @param name 滤镜名称
     * @return true 成功移除，false 未找到
     */
    bool RemoveFilter(const std::string& name);

    /**
     * @brief 获取滤镜
     *
     * @param name 滤镜名称
     * @return 滤镜指针，未找到时返回 nullptr
     */
    FilterPtr GetFilter(const std::string& name) const;

    /**
     * @brief 获取所有滤镜
     */
    const std::vector<FilterPtr>& GetFilters() const {
        return filters_;
    }

    /**
     * @brief 获取滤镜数量
     */
    size_t GetFilterCount() const {
        return filters_.size();
    }

    /**
     * @brief 清空所有滤镜
     */
    void Clear();

    // =========================================================================
    // 启用/禁用控制
    // =========================================================================
    /**
     * @brief 设置滤镜启用状态
     *
     * @param name 滤镜名称
     * @param enabled 是否启用
     * @return true 成功，false 滤镜不存在
     */
    bool SetFilterEnabled(const std::string& name, bool enabled);

    /**
     * @brief 检查滤镜是否启用
     *
     * @param name 滤镜名称
     * @return true 启用，false 禁用或不存在
     */
    bool IsFilterEnabled(const std::string& name) const;

    /**
     * @brief 启用所有滤镜
     */
    void EnableAllFilters();

    /**
     * @brief 禁用所有滤镜
     */
    void DisableAllFilters();

    // =========================================================================
    // IFrameProcessor 实现
    // =========================================================================
    /**
     * @brief 处理一帧数据
     *
     * 【处理流程】
     * 1. 检查是否有滤镜
     * 2. 按顺序执行每个启用的滤镜
     * 3. 根据配置决定是否在错误时停止
     *
     * @param input 输入帧数据
     * @param output 输出缓冲区
     * @return ProcessResult 处理结果
     */
    ProcessResult Process(const FrameData& input, uint8_t* output) override;

    std::string GetName() const override {
        return "FilterChain";
    }

    std::string GetDescription() const override;

    // =========================================================================
    // 配置管理
    // =========================================================================
    /**
     * @brief 获取配置
     */
    const FilterChainConfig& GetConfig() const {
        return config_;
    }

    /**
     * @brief 设置配置
     */
    void SetConfig(const FilterChainConfig& config) {
        config_ = config;
    }

    // =========================================================================
    // 性能监控
    // =========================================================================
    /**
     * @brief 获取总处理时间（微秒）
     */
    int64_t GetTotalProcessingTimeUs() const {
        return totalProcessingTimeUs_;
    }

    /**
     * @brief 获取平均处理时间（微秒）
     */
    int64_t GetAverageProcessingTimeUs() const {
        return processedFrameCount_ > 0 ?
               totalProcessingTimeUs_ / processedFrameCount_ : 0;
    }

    /**
     * @brief 重置性能统计
     */
    void ResetPerformanceStats();

    // =========================================================================
    // 析构函数
    // =========================================================================
    ~FilterChain() override = default;

protected:
    /**
     * @brief 构造函数（使用工厂方法创建）
     */
    explicit FilterChain(const FilterChainConfig& config);

private:
    // =========================================================================
    // 成员变量
    // =========================================================================

    /** 滤镜列表 */
    std::vector<FilterPtr> filters_;

    /** 滤镜名称到索引的映射（快速查找） */
    std::unordered_map<std::string, size_t> filterIndex_;

    /** 配置 */
    FilterChainConfig config_;

    /** 互斥锁（保护滤镜列表） */
    mutable std::mutex mutex_;

    /** 性能统计：总处理时间（微秒） */
    std::atomic<int64_t> totalProcessingTimeUs_{0};

    /** 性能统计：已处理帧数 */
    std::atomic<uint64_t> processedFrameCount_{0};

    /** 临时缓冲区（用于多滤镜处理） */
    std::unique_ptr<uint8_t[]> tempBuffer_;

    /** 临时缓冲区大小 */
    size_t tempBufferSize_;
};

// ============================================================================
// 智能指针类型别名
// ============================================================================
using FilterChainPtr = std::shared_ptr<FilterChain>;

} // namespace processor
} // namespace camera_stream

#endif // CAMERA_STREAM_FILTER_CHAIN_H
