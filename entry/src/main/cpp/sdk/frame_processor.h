/**
 * ============================================================================
 * frame_processor.h - 帧处理管道
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义了全局的帧处理管道，整合 VideoConverter 和 FilterChain
 *
 * 【设计原则应用】
 * 1. 【单一职责原则 SRP】
 *    - 只负责帧处理流程的管理
 *    - 不包含渲染逻辑
 *
 * 2. 【依赖倒置原则 DIP】
 *    - 依赖 IFrameProcessor 接口
 *    - 不依赖具体实现
 *
 * 【数据流】
 * YUV 数据 → VideoConverter (YUV→RGBA) → FilterChain (滤镜) → RGBA 输出
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_FRAME_PROCESSOR_H
#define CAMERA_STREAM_FRAME_PROCESSOR_H

#include "core/i_frame_processor.h"
#include "core/video_converter.h"
#include "processor/filter_chain.h"
#include "processor/filters/grayscale_filter.h"
#include "processor/i_filter.h"
#include <memory>
#include <mutex>
#include <string>
#include <cstdint>

namespace camera_stream {
namespace sdk {

// ============================================================================
// 帧处理管道
// ============================================================================
/**
 * @brief 帧处理管道
 *
 * 【设计模式：管道模式 Pipeline Pattern】
 * - 数据依次经过多个处理器
 * - 每个处理器负责特定的转换
 *
 * 【处理流程】
 * 1. VideoConverter: YUV → RGBA
 * 2. FilterChain: 应用滤镜
 *
 * 【线程安全】
 * - 使用 mutex 保护内部状态
 * - Process 方法可从任意线程调用
 */
class FrameProcessorPipeline {
public:
    /**
     * @brief 获取全局单例
     */
    static FrameProcessorPipeline& GetInstance();

    /**
     * @brief 初始化处理管道
     */
    bool Initialize();

    /**
     * @brief 处理一帧数据
     *
     * @param inputYUV 输入YUV数据
     * @param width 宽度
     * @param height 高度
     * @param outputRGBA 输出RGBA缓冲区（需预分配）
     * @return 是否成功
     */
    bool ProcessFrame(const uint8_t* inputYUV, int width, int height,
                      uint8_t* outputRGBA);

    /**
     * @brief 设置滤镜启用状态
     */
    bool SetFilterEnabled(const std::string& filterName, bool enabled);

    /**
     * @brief 设置滤镜参数
     */
    bool SetFilterParam(const std::string& filterName,
                       const std::string& paramName, double value);

    /**
     * @brief 获取VideoConverter
     */
    std::shared_ptr<core::VideoConverter> GetConverter() {
        return converter_;
    }

    /**
     * @brief 获取FilterChain
     */
    std::shared_ptr<processor::FilterChain> GetFilterChain() {
        return filterChain_;
    }

private:
    FrameProcessorPipeline();
    ~FrameProcessorPipeline() = default;

    // 禁止拷贝和移动
    FrameProcessorPipeline(const FrameProcessorPipeline&) = delete;
    FrameProcessorPipeline& operator=(const FrameProcessorPipeline&) = delete;

    /** YUV → RGBA 转换器 */
    std::shared_ptr<core::VideoConverter> converter_;

    /** 滤镜链 */
    std::shared_ptr<processor::FilterChain> filterChain_;

    /** 黑白滤镜 */
    std::shared_ptr<processor::GrayscaleFilter> grayscaleFilter_;

    /** 是否已初始化 */
    bool initialized_;

    /** 互斥锁 */
    std::mutex mutex_;
};

} // namespace sdk
} // namespace camera_stream

#endif // CAMERA_STREAM_FRAME_PROCESSOR_H
