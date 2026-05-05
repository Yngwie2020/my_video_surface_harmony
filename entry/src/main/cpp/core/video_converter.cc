/**
 * ============================================================================
 * VideoConverter.cpp - 视频格式转换器实现
 * ============================================================================
 */

#include "video_converter.h"
#include <cstring>
#include <algorithm>
#include <cmath>

#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

namespace camera_stream {
namespace core {

// ============================================================================
// 日志宏
// ============================================================================
#define LOG_TAG "VideoConverter"
#define LOGI(...) printf("[I][%s] ", LOG_TAG); printf(__VA_ARGS__); printf("\n")
#define LOGE(...) printf("[E][%s] ", LOG_TAG); printf(__VA_ARGS__); printf("\n")
#define LOGW(...) printf("[W][%s] ", LOG_TAG); printf(__VA_ARGS__); printf("\n")

// ============================================================================
// YUV → RGB 转换常量 (ITU-R BT.601)
// ============================================================================
// YUV 到 RGB 的转换公式（标准 JPEG 范围）：
// R = Y + 1.402 * (V - 128)
// G = Y - 0.344 * (U - 128) - 0.714 * (V - 128)
// B = Y + 1.772 * (U - 128)

// 定点数优化：乘以 256 后取整
const int C_Y = 256;                      // Y 系数
const int C_RV = 359;                     // 1.402 * 256
const int C_GU = 88;                      // 0.344 * 256
const int C_GV = 183;                     // 0.714 * 256
const int C_BU = 454;                     // 1.772 * 256

// ============================================================================
// 工厂方法
// ============================================================================
std::shared_ptr<VideoConverter> VideoConverter::Create(const ConvertConfig& config) {
    return std::shared_ptr<VideoConverter>(new VideoConverter(config));
}

std::shared_ptr<VideoConverter> VideoConverter::CreateDefault() {
    return Create(ConvertConfig::Default());
}

// ============================================================================
// 构造/析构
// ============================================================================
VideoConverter::VideoConverter(const ConvertConfig& config)
    : config_(config)
    , lookupTable_(nullptr)
    , threadPool_(nullptr)
    , initialized_(false) {
    LOGI("VideoConverter created: input=%d, output=%d, neon=%d",
         static_cast<int>(config_.inputFormat),
         static_cast<int>(config_.outputFormat),
         config_.useNeon);

    // 初始化
    initialized_ = Initialize();
}

VideoConverter::~VideoConverter() {
    LOGI("VideoConverter destroying");
    Release();
}

// ============================================================================
// IFrameProcessor 实现
// ============================================================================
ProcessResult VideoConverter::Process(const FrameData& input, uint8_t* output) {
    // 验证输入
    if (!input.IsValid()) {
        LOGE("Invalid input data");
        return ProcessResult::kInvalidData;
    }

    if (output == nullptr) {
        LOGE("Output buffer is null");
        return ProcessResult::kInvalidData;
    }

    // 根据输入格式选择转换函数
    ProcessResult result = ProcessResult::kNotSupported;

    switch (config_.inputFormat) {
        case PixelFormat::YUV_420_SP:
            // HarmonyOS 相机输出 NV21 格式
            result = ConvertNV21ToRGBA(input.data, output, input.width, input.height);
            break;

        case PixelFormat::YUV_420_P:
            result = ConvertI420ToRGBA(input.data, output, input.width, input.height);
            break;

        default:
            LOGE("Unsupported input format: %d", static_cast<int>(config_.inputFormat));
            return ProcessResult::kNotSupported;
    }

    return result;
}

std::string VideoConverter::GetDescription() const {
    char buffer[256];
    snprintf(buffer, sizeof(buffer),
             "VideoConverter: %d → %d, NEON=%s",
             static_cast<int>(config_.inputFormat),
             static_cast<int>(config_.outputFormat),
             config_.useNeon ? "yes" : "no");
    return std::string(buffer);
}

// ============================================================================
// 格式设置
// ============================================================================
bool VideoConverter::SetInputFormat(PixelFormat format) {
    // 检查是否支持
    if (format != PixelFormat::YUV_420_SP &&
        format != PixelFormat::YUV_420_P) {
        LOGE("Unsupported input format: %d", static_cast<int>(format));
        return false;
    }

    config_.inputFormat = format;
    return true;
}

bool VideoConverter::SetOutputFormat(PixelFormat format) {
    // 目前只支持 RGBA 输出
    if (format != PixelFormat::RGBA_8888) {
        LOGE("Unsupported output format: %d", static_cast<int>(format));
        return false;
    }

    config_.outputFormat = format;
    return true;
}

// ============================================================================
// 静态工具方法
// ============================================================================
size_t VideoConverter::CalculateOutputSize(int width, int height, PixelFormat format) {
    switch (format) {
        case PixelFormat::RGBA_8888:
        case PixelFormat::BGRA_8888:
            return static_cast<size_t>(width) * height * 4;

        case PixelFormat::RGB_565:
            return static_cast<size_t>(width) * height * 2;

        case PixelFormat::YUV_420_SP:
        case PixelFormat::YUV_420_P:
            return static_cast<size_t>(width) * height * 3 / 2;

        default:
            return 0;
    }
}

YUVLayout VideoConverter::ParseYUV420SP(const uint8_t* data, size_t size,
                                         int width, int height, bool isNV12) {
    YUVLayout layout{};
    layout.width = width;
    layout.height = height;
    layout.yPlane = data;
    layout.yStride = width;

    const size_t ySize = width * height;
    if (isNV12) {
        // NV12: Y 平面后是 UV 交错
        layout.uPlane = data + ySize;
        layout.vPlane = data + ySize + 1;  // V 在 UV 交错中的偏移
        layout.uStride = width;
        layout.vStride = width;
    } else {
        // NV21: Y 平面后是 VU 交错
        layout.vPlane = data + ySize;
        layout.uPlane = data + ySize + 1;  // U 在 VU 交错中的偏移
        layout.uStride = width;
        layout.vStride = width;
    }

    return layout;
}

bool VideoConverter::IsNeonSupported() {
#ifdef __ARM_NEON
    return true;
#else
    return false;
#endif
}

// ============================================================================
// 转换实现：NV21 → RGBA
// ============================================================================
ProcessResult VideoConverter::ConvertNV21ToRGBA(const uint8_t* yuv,
                                                 uint8_t* rgba,
                                                 int width, int height) {
    // NV21 格式：YYYYYYYY VUVU
    const uint8_t* yPlane = yuv;
    const uint8_t* vuPlane = yuv + width * height;

    const int rgbaStride = width * 4;

#ifdef __ARM_NEON
    if (config_.useNeon) {
        ConvertYUV420SPToRGBA_NEON(yPlane, vuPlane, rgba, width, height);
        return ProcessResult::kSuccess;
    }
#endif

    // C 版本
    for (int y = 0; y < height; ++y) {
        const uint8_t* yRow = yPlane + y * width;
        const uint8_t* vuRow = vuPlane + (y / 2) * width;
        uint8_t* rgbaRow = rgba + y * rgbaStride;

        for (int x = 0; x < width; ++x) {
            const int yIndex = x;
            const int uvIndex = (x & 0x1) == 0 ? x : x - 1;  // 偶数索引

            const int yValue = yRow[yIndex];
            const int vValue = vuRow[uvIndex];
            const int uValue = vuRow[uvIndex + 1];

            uint8_t r, g, b;
            YUVToRGB(yValue, uValue, vValue, r, g, b);

            // 写入 RGBA
            rgbaRow[x * 4 + 0] = r;
            rgbaRow[x * 4 + 1] = g;
            rgbaRow[x * 4 + 2] = b;
            rgbaRow[x * 4 + 3] = 255;  // Alpha
        }
    }

    return ProcessResult::kSuccess;
}

// ============================================================================
// 转换实现：NV12 → RGBA
// ============================================================================
ProcessResult VideoConverter::ConvertNV12ToRGBA(const uint8_t* yuv,
                                                 uint8_t* rgba,
                                                 int width, int height) {
    // NV12 格式：YYYYYYYY UVUV
    const uint8_t* yPlane = yuv;
    const uint8_t* uvPlane = yuv + width * height;

    const int rgbaStride = width * 4;

#ifdef __ARM_NEON
    if (config_.useNeon) {
        ConvertYUV420SPToRGBA_NEON(yPlane, uvPlane, rgba, width, height);
        return ProcessResult::kSuccess;
    }
#endif

    // C 版本
    for (int y = 0; y < height; ++y) {
        const uint8_t* yRow = yPlane + y * width;
        const uint8_t* uvRow = uvPlane + (y / 2) * width;
        uint8_t* rgbaRow = rgba + y * rgbaStride;

        for (int x = 0; x < width; ++x) {
            const int yIndex = x;
            const int uvIndex = (x & 0x1) == 0 ? x : x - 1;

            const int yValue = yRow[yIndex];
            const int uValue = uvRow[uvIndex];
            const int vValue = uvRow[uvIndex + 1];

            uint8_t r, g, b;
            YUVToRGB(yValue, uValue, vValue, r, g, b);

            rgbaRow[x * 4 + 0] = r;
            rgbaRow[x * 4 + 1] = g;
            rgbaRow[x * 4 + 2] = b;
            rgbaRow[x * 4 + 3] = 255;
        }
    }

    return ProcessResult::kSuccess;
}

// ============================================================================
// 转换实现：I420 → RGBA
// ============================================================================
ProcessResult VideoConverter::ConvertI420ToRGBA(const uint8_t* yuv,
                                                 uint8_t* rgba,
                                                 int width, int height) {
    // I420 格式：YYYYYYYY UU VV
    const uint8_t* yPlane = yuv;
    const uint8_t* uPlane = yuv + width * height;
    const uint8_t* vPlane = uPlane + width * height / 4;

    const int rgbaStride = width * 4;
    const int uvStride = width / 2;

    for (int y = 0; y < height; ++y) {
        const uint8_t* yRow = yPlane + y * width;
        const uint8_t* uRow = uPlane + (y / 2) * uvStride;
        const uint8_t* vRow = vPlane + (y / 2) * uvStride;
        uint8_t* rgbaRow = rgba + y * rgbaStride;

        for (int x = 0; x < width; ++x) {
            const int yValue = yRow[x];
            const int uValue = uRow[x / 2];
            const int vValue = vRow[x / 2];

            uint8_t r, g, b;
            YUVToRGB(yValue, uValue, vValue, r, g, b);

            rgbaRow[x * 4 + 0] = r;
            rgbaRow[x * 4 + 1] = g;
            rgbaRow[x * 4 + 2] = b;
            rgbaRow[x * 4 + 3] = 255;
        }
    }

    return ProcessResult::kSuccess;
}

// ============================================================================
// NEON 优化版本
// ============================================================================
#ifdef __ARM_NEON
void VideoConverter::ConvertYUV420SPToRGBA_NEON(const uint8_t* yData,
                                                 const uint8_t* uvData,
                                                 uint8_t* rgba,
                                                 int width, int height) {
    // NEON 版本：一次处理 8 个像素
    for (int yPos = 0; yPos < height; ++yPos) {
        const uint8_t* yRow = yData + yPos * width;
        const uint8_t* uvRow = uvData + (yPos / 2) * width;
        uint8_t* rgbaRow = rgba + yPos * width * 4;

        int xPos = 0;

        // 暂时使用 C 版本（NEON 实现待完成）
        for (; xPos < width; ++xPos) {
            const int yValue = yRow[xPos];
            // NV21 格式：VU 交错
            const int vValue = uvRow[xPos + ((xPos & 1) ? 1 : 0)];
            const int uValue = uvRow[xPos + ((xPos & 1) ? 0 : 1)];

            uint8_t r, g, b;
            YUVToRGB(yValue, uValue, vValue, r, g, b);

            rgbaRow[xPos * 4 + 0] = r;
            rgbaRow[xPos * 4 + 1] = g;
            rgbaRow[xPos * 4 + 2] = b;
            rgbaRow[xPos * 4 + 3] = 255;
        }
    }
}
#endif

// ============================================================================
// 内联 YUV → RGB 转换
// ============================================================================
void VideoConverter::YUVToRGB(int y, int u, int v, uint8_t& r, uint8_t& g, uint8_t& b) {
    // 调整 U, V 到有符号范围
    const int uSigned = u - 128;
    const int vSigned = v - 128;

    // 应用转换公式（定点数优化）
    const int rTemp = C_Y * y + C_RV * vSigned;
    const int gTemp = C_Y * y - C_GU * uSigned - C_GV * vSigned;
    const int bTemp = C_Y * y + C_BU * uSigned;

    // 右移 8 位（除以 256）并限制范围（手动 clamp）
    auto clamp8 = [](int val) -> uint8_t {
        if (val < 0) return 0;
        if (val > 255) return 255;
        return static_cast<uint8_t>(val);
    };

    r = clamp8(rTemp >> 8);
    g = clamp8(gTemp >> 8);
    b = clamp8(bTemp >> 8);
}

} // namespace core
} // namespace camera_stream
