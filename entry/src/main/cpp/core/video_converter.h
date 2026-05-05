/**
 * ============================================================================
 * VideoConverter.h - 视频格式转换器
 * ============================================================================
 *
 * 【设计原则：单一职责原则 SRP】
 * - 只负责视频格式转换
 * - 不包含滤镜、算法等逻辑
 *
 * 【设计原则：依赖倒置原则 DIP】
 * - 实现 IFrameProcessor 接口
 * - 可以作为处理管道的一部分
 *
 * 【性能优化】
 * - NEON SIMD 指令加速（ARM 架构）
 * - 多线程并行处理
 * - 查找表优化（LUT）
 *
 * 【新人学习笔记】
 * - YUV：亮度+色度颜色空间，相机输出格式
 * - RGBA：红绿蓝+透明度，显示格式
 * - 转换需要计算：每个像素从 YUV 计算出 RGB
 *
 * 【Android 类比】
 * 类似于 Android 的 RenderScript 或 YuvToRgbConverter
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_VIDEO_CONVERTER_H
#define CAMERA_STREAM_VIDEO_CONVERTER_H

#include "i_frame_processor.h"
#include "video_config.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <limits>

namespace camera_stream {
namespace core {

// ============================================================================
// YUV 格式描述
// ============================================================================
/**
 * @brief YUV 平面布局
 *
 * 【YUV420 格式说明】
 * - Y 平面：宽度 × 高度 字节
 * - U 平面：宽度 × 高度 / 4 字节
 * - V 平面：宽度 × 高度 / 4 字节
 * - 总大小：宽度 × 高度 × 1.5 字节
 */
struct YUVLayout {
    /** Y 平面起始位置 */
    const uint8_t* yPlane;

    /** U 平面起始位置 */
    const uint8_t* uPlane;

    /** V 平面起始位置 */
    const uint8_t* vPlane;

    /** Y 平面行跨度（字节） */
    int yStride;

    /** U 平面行跨度（字节） */
    int uStride;

    /** V 平面行跨度（字节） */
    int vStride;

    /** 像素宽度 */
    int width;

    /** 像素高度 */
    int height;

    /**
     * @brief 获取 YUV 数据总大小
     */
    size_t GetTotalSize() const {
        return static_cast<size_t>(yStride * height) +
               static_cast<size_t>(uStride * height / 2) +
               static_cast<size_t>(vStride * height / 2);
    }
};

// ============================================================================
// 转换配置
// ============================================================================
/**
 * @brief 转换配置
 *
 * 【设计原则：配置对象模式】
 * - 封装转换相关配置
 * - 便于扩展和修改
 */
struct ConvertConfig {
    /** 输入格式 */
    PixelFormat inputFormat;

    /** 输出格式 */
    PixelFormat outputFormat;

    /** 是否使用 NEON 加速 */
    bool useNeon;

    /** 线程数（0 = 自动） */
    int numThreads;

    /** 是否原地转换（输入输出相同） */
    bool inPlace;

    /**
     * @brief 默认配置（YUV420SP → RGBA，NEON 加速）
     */
    static ConvertConfig Default() {
        return ConvertConfig{
            PixelFormat::YUV_420_SP,
            PixelFormat::RGBA_8888,
            true,   // useNeon
            0,      // auto threads
            false   // not in-place
        };
    }

    /**
     * @brief 快速配置（无加速，单线程）
     */
    static ConvertConfig Fast() {
        return ConvertConfig{
            PixelFormat::YUV_420_SP,
            PixelFormat::RGBA_8888,
            false,  // no NEON
            1,      // single thread
            false
        };
    }
};

// ============================================================================
// 视频格式转换器
// ============================================================================
/**
 * @brief 视频格式转换器
 *
 * 【设计模式：策略模式】
 * - 实现不同的转换策略
 * - 可在运行时切换
 *
 * 【支持格式】
 * 输入：YUV420SP (NV21/NV12), YUV420P (I420)
 * 输出：RGBA8888, BGRA8888
 *
 * 【性能优化】
 * - NEON SIMD：4 像素并行处理
 * - 多线程：行级并行
 * - 查找表：预计算颜色转换系数
 *
 * 【线程安全】
 * - Process 方法线程安全
 * - 可以多线程并发调用
 *
 * 【新人学习笔记】
 * - "模板"：编译时多态，性能更好
 * - "内联"：减少函数调用开销
 * - "常量表达式"：编译时计算
 */
class VideoConverter : public IFrameProcessor {
public:
    // =========================================================================
    // 工厂方法
    // =========================================================================
    /**
     * @brief 创建转换器
     *
     * @param config 转换配置
     * @return 转换器智能指针
     */
    static std::shared_ptr<VideoConverter> Create(const ConvertConfig& config = ConvertConfig::Default());

    /**
     * @brief 创建默认转换器（YUV420SP → RGBA）
     */
    static std::shared_ptr<VideoConverter> CreateDefault();

    // =========================================================================
    // 核心处理方法
    // =========================================================================
    /**
     * @brief 转换一帧数据
     *
     * 【处理流程】
     * 1. 验证输入数据
     * 2. 根据输入格式解析 YUV 布局
     * 3. 调用对应的转换函数
     * 4. 返回处理结果
     *
     * @param input 输入帧数据（YUV 格式）
     * @param output 输出缓冲区（RGBA 格式）
     * @return ProcessResult 处理结果
     */
    ProcessResult Process(const FrameData& input, uint8_t* output) override;

    // =========================================================================
    // 元数据方法
    // =========================================================================
    std::string GetName() const override {
        return "VideoConverter";
    }

    std::string GetDescription() const override;

    // =========================================================================
    // 配置方法
    // =========================================================================
    /**
     * @brief 获取转换配置
     */
    const ConvertConfig& GetConfig() const {
        return config_;
    }

    /**
     * @brief 设置输入格式
     *
     * @param format 输入格式
     * @return true 成功，false 不支持
     */
    bool SetInputFormat(PixelFormat format);

    /**
     * @brief 获取输入格式
     */
    PixelFormat GetInputFormat() const {
        return config_.inputFormat;
    }

    /**
     * @brief 设置输出格式
     *
     * @param format 输出格式
     * @return true 成功，false 不支持
     */
    bool SetOutputFormat(PixelFormat format);

    /**
     * @brief 获取输出格式
     */
    PixelFormat GetOutputFormat() const {
        return config_.outputFormat;
    }

    // =========================================================================
    // 静态工具方法
    // =========================================================================
    /**
     * @brief 计算输出缓冲区大小
     *
     * @param width 宽度
     * @param height 高度
     * @param format 输出格式
     * @return 所需字节数
     */
    static size_t CalculateOutputSize(int width, int height, PixelFormat format);

    /**
     * @brief 解析 YUV420SP 布局
     *
     * @param data 数据指针
     * @param size 数据大小
     * @param width 宽度
     * @param height 高度
     * @param isNV12 true=NV12, false=NV21
     * @return YUV 布局
     */
    static YUVLayout ParseYUV420SP(const uint8_t* data, size_t size,
                                   int width, int height, bool isNV12 = false);

    /**
     * @brief 检查 NEON 支持
     *
     * @return true 支持，false 不支持
     */
    static bool IsNeonSupported();

    // =========================================================================
    // 析构函数
    // =========================================================================
    ~VideoConverter() override;

protected:
    /**
     * @brief 构造函数（使用工厂方法创建）
     */
    explicit VideoConverter(const ConvertConfig& config);

private:
    // =========================================================================
    // 转换实现（不同格式组合）
    // =========================================================================

    /**
     * @brief YUV420SP NV21 → RGBA
     */
    ProcessResult ConvertNV21ToRGBA(const uint8_t* yuv, uint8_t* rgba,
                                     int width, int height);

    /**
     * @brief YUV420SP NV12 → RGBA
     */
    ProcessResult ConvertNV12ToRGBA(const uint8_t* yuv, uint8_t* rgba,
                                     int width, int height);

    /**
     * @brief YUV420P I420 → RGBA
     */
    ProcessResult ConvertI420ToRGBA(const uint8_t* yuv, uint8_t* rgba,
                                     int width, int height);

    // =========================================================================
    // NEON 优化版本
    // =========================================================================

#ifdef __ARM_NEON
    /**
     * @brief YUV420SP → RGBA (NEON 版本)
     */
    void ConvertYUV420SPToRGBA_NEON(const uint8_t* y, const uint8_t* uv,
                                     uint8_t* rgba, int width, int height);
#endif

    // =========================================================================
    // 通用转换函数
    // =========================================================================

    /**
     * @brief YUV → RGB 转换（单像素）
     *
     * @param y Y 值 (0-255)
     * @param u U 值 (0-255, 中心128)
     * @param v V 值 (0-255, 中心128)
     * @param r 输出 R
     * @param g 输出 G
     * @param b 输出 B
     */
    static inline void YUVToRGB(int y, int u, int v, uint8_t& r, uint8_t& g, uint8_t& b);

    // =========================================================================
    // 成员变量
    // =========================================================================

    /** 转换配置 */
    ConvertConfig config_;

    /** 查找表（可选优化） */
    std::unique_ptr<uint8_t[]> lookupTable_;

    /** 线程池（可选） */
    void* threadPool_;  // 使用 void* 避免头文件依赖

    /** 是否已初始化 */
    bool initialized_;
};

// ============================================================================
// 智能指针类型别名
// ============================================================================
using VideoConverterPtr = std::shared_ptr<VideoConverter>;

} // namespace core
} // namespace camera_stream

#endif // CAMERA_STREAM_VIDEO_CONVERTER_H
