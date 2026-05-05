/**
 * ============================================================================
 * frame_processor.cpp - 帧处理管道实现
 * ============================================================================
 */

#include "sdk/frame_processor.h"
#include <cstring>

namespace camera_stream {
namespace sdk {

// ============================================================================
// 日志宏定义
// ============================================================================
#define LOG_TAG "FrameProcessor"
#define LOGI(fmt, ...) printf("[I][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)
#define LOGE(fmt, ...) printf("[E][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)

// ============================================================================
// 构造函数
// ============================================================================
FrameProcessorPipeline::FrameProcessorPipeline()
    : initialized_(false) {
    LOGI("FrameProcessorPipeline created");
}

// ============================================================================
// GetInstance - 获取全局单例
// ============================================================================
FrameProcessorPipeline& FrameProcessorPipeline::GetInstance() {
    static FrameProcessorPipeline instance;
    return instance;
}

// ============================================================================
// Initialize - 初始化处理管道
// ============================================================================
bool FrameProcessorPipeline::Initialize() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (initialized_) {
        LOGI("Already initialized");
        return true;
    }

    LOGI("Initializing frame processor pipeline...");

    // 创建 VideoConverter (YUV → RGBA)
    auto convertConfig = core::ConvertConfig::Default();
    converter_ = core::VideoConverter::Create(convertConfig);

    if (!converter_) {
        LOGE("Failed to create VideoConverter");
        return false;
    }

    // 创建滤镜链（使用工厂方法）
    filterChain_ = processor::FilterChain::Create();

    // 创建黑白滤镜（使用工厂方法）
    grayscaleFilter_ = processor::GrayscaleFilter::Create();

    // 初始化滤镜链
    if (!filterChain_->Initialize()) {
        LOGE("Failed to initialize FilterChain");
        return false;
    }

    // 添加滤镜到滤镜链
    filterChain_->AddFilter(grayscaleFilter_);

    initialized_ = true;
    LOGI("Frame processor pipeline initialized successfully");
    LOGI("  - VideoConverter: YUV420SP → RGBA");
    LOGI("  - FilterChain: GrayscaleFilter (enabled)");

    return true;
}

// ============================================================================
// ProcessFrame - 处理一帧数据
// ============================================================================
bool FrameProcessorPipeline::ProcessFrame(const uint8_t* inputYUV,
                                          int width, int height,
                                          uint8_t* outputRGBA) {
    // 自动初始化（如果尚未初始化）
    if (!initialized_) {
        if (!Initialize()) {
            return false;
        }
    }

    // 准备输入帧数据 (YUV420SP)
    core::FrameData inputFrame;
    inputFrame.data = inputYUV;
    inputFrame.width = width;
    inputFrame.height = height;
    inputFrame.stride = width;  // Y平面宽度
    inputFrame.timestamp = 0;
    inputFrame.frameNumber = 0;

    // 步骤1: YUV → RGBA 转换
    /**
     * 【处理流程】
     * - VideoConverter 将 YUV420SP 格式转换为 RGBA8888
     * - 使用 ITU-R BT.601 标准的转换系数
     */
    auto convertResult = converter_->Process(inputFrame, outputRGBA);

    if (convertResult != core::ProcessResult::kSuccess) {
        LOGE("VideoConverter failed: %d", static_cast<int>(convertResult));
        return false;
    }

    // 步骤2: 应用滤镜链
    /**
     * 【处理流程】
     * - 滤镜链依次处理每个滤镜
     * - 当前包含 GrayscaleFilter（黑白滤镜）
     * - 滤镜处理 RGBA 格式数据
     */
    core::FrameData rgbaFrame;
    rgbaFrame.data = outputRGBA;
    rgbaFrame.width = width;
    rgbaFrame.height = height;
    rgbaFrame.stride = width * 4;  // RGBA: 4字节/像素
    rgbaFrame.timestamp = 0;
    rgbaFrame.frameNumber = 0;

    auto filterResult = filterChain_->Process(rgbaFrame, outputRGBA);

    if (filterResult != core::ProcessResult::kSuccess) {
        LOGE("FilterChain failed: %d", static_cast<int>(filterResult));
        // 滤镜失败不影响整体成功（已转换完成）
    }

    return true;
}

// ============================================================================
// SetFilterEnabled - 设置滤镜启用状态
// ============================================================================
bool FrameProcessorPipeline::SetFilterEnabled(const std::string& filterName,
                                              bool enabled) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!filterChain_) {
        LOGE("FilterChain not initialized");
        return false;
    }

    // 查找并设置滤镜
    const auto& filters = filterChain_->GetFilters();
    for (const auto& filter : filters) {
        if (filter->GetName() == filterName) {
            // 转换为 IFilter 指针以调用 SetEnabled
            auto iFilter = std::dynamic_pointer_cast<processor::IFilter>(filter);
            if (iFilter) {
                iFilter->SetEnabled(enabled);
                LOGI("Filter '%s' %s", filterName.c_str(),
                     enabled ? "enabled" : "disabled");
                return true;
            }
        }
    }

    LOGE("Filter '%s' not found", filterName.c_str());
    return false;
}

// ============================================================================
// SetFilterParam - 设置滤镜参数
// ============================================================================
bool FrameProcessorPipeline::SetFilterParam(const std::string& filterName,
                                           const std::string& paramName,
                                           double value) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!filterChain_) {
        LOGE("FilterChain not initialized");
        return false;
    }

    // 查找并设置滤镜参数
    const auto& filters = filterChain_->GetFilters();
    for (const auto& filter : filters) {
        if (filter->GetName() == filterName) {
            bool success = filter->SetParameter(paramName, value);
            if (success) {
                LOGI("Filter '%s' parameter '%s' set to %f",
                     filterName.c_str(), paramName.c_str(), value);
            } else {
                LOGE("Failed to set parameter '%s' for filter '%s'",
                     paramName.c_str(), filterName.c_str());
            }
            return success;
        }
    }

    LOGE("Filter '%s' not found", filterName.c_str());
    return false;
}

} // namespace sdk
} // namespace camera_stream
