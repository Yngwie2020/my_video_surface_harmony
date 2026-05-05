/**
 * ============================================================================
 * GrayscaleFilter.cpp - 黑白滤镜实现
 * ============================================================================
 */

#include "grayscale_filter.h"
#include <cstring>
#include <algorithm>

namespace camera_stream {
namespace processor {

// ============================================================================
// 日志宏
// ============================================================================
#define LOG_TAG "GrayscaleFilter"
#define LOGI(...) printf("[I][%s] ", LOG_TAG); printf(__VA_ARGS__); printf("\n")
#define LOGE(...) printf("[E][%s] ", LOG_TAG); printf(__VA_ARGS__); printf("\n")

// ============================================================================
// 工厂方法
// ============================================================================
std::shared_ptr<GrayscaleFilter> GrayscaleFilter::Create() {
    return std::shared_ptr<GrayscaleFilter>(new GrayscaleFilter());
}

std::shared_ptr<GrayscaleFilter> GrayscaleFilter::Create(float intensity) {
    return std::shared_ptr<GrayscaleFilter>(new GrayscaleFilter(intensity));
}

// ============================================================================
// 构造函数
// ============================================================================
GrayscaleFilter::GrayscaleFilter()
    : IFilter(true)
    , intensity_(1.0f)
    , intensityFixed_(256) {
    LOGI("GrayscaleFilter created (intensity=1.0)");
}

GrayscaleFilter::GrayscaleFilter(float intensity)
    : IFilter(true)
    , intensity_(intensity)
    , intensityFixed_(static_cast<int>(intensity * 256)) {
    // 限制强度范围
    intensity_ = std::max(0.0f, std::min(1.0f, intensity));
    intensityFixed_ = static_cast<int>(intensity_ * 256);

    LOGI("GrayscaleFilter created (intensity=%.2f)", intensity_);
}

// ============================================================================
// IFrameProcessor 实现
// ============================================================================
ProcessResult GrayscaleFilter::Process(const FrameData& input, uint8_t* output) {
    if (!input.IsValid()) {
        LOGE("Invalid input data");
        return ProcessResult::kInvalidData;
    }

    if (!IsEnabled()) {
        // 禁用时直接拷贝
        const size_t dataSize = input.GetDataSize();
        std::memcpy(output, input.data, dataSize);
        return ProcessResult::kSkipped;
    }

    // 逐行处理
    for (int y = 0; y < input.height; ++y) {
        const uint8_t* inputRow = input.data + y * input.stride;
        uint8_t* outputRow = output + y * input.stride;

        ProcessRow(inputRow, outputRow, input.width);
    }

    return ProcessResult::kSuccess;
}

// ============================================================================
// 参数管理
// ============================================================================
bool GrayscaleFilter::SetParameter(const std::string& key, double value) {
    if (key == "intensity") {
        intensity_ = static_cast<float>(std::max(0.0, std::min(1.0, value)));
        intensityFixed_ = static_cast<int>(intensity_ * 256);
        LOGI("Intensity set to %.2f", intensity_);
        return true;
    }
    return false;
}

double GrayscaleFilter::GetParameter(const std::string& key) const {
    if (key == "intensity") {
        return static_cast<double>(intensity_);
    }
    return std::numeric_limits<double>::quiet_NaN();
}

std::string GrayscaleFilter::GetParameterInfo(const std::string& key) const {
    if (key == "intensity") {
        return "Grayscale intensity (0.0=original, 1.0=full grayscale)";
    }
    return "";
}

// ============================================================================
// 处理实现
// ============================================================================
void GrayscaleFilter::ProcessRow(const uint8_t* input, uint8_t* output, int width) {
    for (int x = 0; x < width; ++x) {
        const uint8_t* src = input + x * 4;
        uint8_t* dst = output + x * 4;

        const uint8_t r = src[0];
        const uint8_t g = src[1];
        const uint8_t b = src[2];
        const uint8_t a = src[3];

        // 计算灰度值
        const uint8_t gray = CalculateGray(r, g, b);

        // 混合原图和灰度图
        if (intensityFixed_ >= 256) {
            // 完全灰度
            dst[0] = gray;
            dst[1] = gray;
            dst[2] = gray;
        } else {
            // 混合
            const int origFixed = 256 - intensityFixed_;
            dst[0] = static_cast<uint8_t>((r * origFixed + gray * intensityFixed_) >> 8);
            dst[1] = static_cast<uint8_t>((g * origFixed + gray * intensityFixed_) >> 8);
            dst[2] = static_cast<uint8_t>((b * origFixed + gray * intensityFixed_) >> 8);
        }

        // 保留 Alpha
        dst[3] = a;
    }
}

// ============================================================================
// 内联灰度计算
// ============================================================================
uint8_t GrayscaleFilter::CalculateGray(uint8_t r, uint8_t g, uint8_t b) {
    // 使用 ITU-R BT.601 加权公式
    // Gray = 0.299 * R + 0.587 * G + 0.114 * B
    // 使用定点数优化
    const int gray = (KR * r + KG * g + KB * b) >> 8;
    return static_cast<uint8_t>(gray);
}

} // namespace processor
} // namespace camera_stream
