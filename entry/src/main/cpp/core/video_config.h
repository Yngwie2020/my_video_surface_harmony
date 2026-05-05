/**
 * ============================================================================
 * video_config.h - 视频配置数据模型
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义了视频渲染所需的配置参数结构体
 *
 * 【设计原则应用】
 * 1. 【单一职责原则 SRP】
 *    - VideoConfig 只负责存储配置参数
 *    - 不包含配置验证、业务逻辑等其他职责
 *
 * 2. 【共同封闭原则 CCP】
 *    - 配置参数的变化被封闭在同一个类中
 *    - 修改配置时只需要修改这个类
 *
 * 3. 【接口隔离原则 ISP】
 *    - 只暴露必要的配置字段
 *    - 不包含无关的配置项
 *
 * 【Android类比】
 * 类似于Android的Camera.Parameters或MediaFormat类
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_VIDEO_CONFIG_H
#define CAMERA_STREAM_VIDEO_CONFIG_H

#include <cstdint>
#include <string>

namespace camera_stream {
namespace core {

// ============================================================================
// 像素格式枚举定义
// ============================================================================
/**
 * @brief 像素格式枚举
 *
 * 【设计原则：无环依赖原则 ADP】
 * 使用枚举而非魔法数字，提高代码可读性
 *
 * 【新人学习笔记】
 * - "枚举"：给数字起有意义的名字
 * - "魔法数字"：代码中直接出现的数字，难以理解
 * - 例如：用 Format::RGBA_8888 代替数字 5
 *
 * 【Android类比】
 * 对应Android的ImageFormat和PixelFormat常量
 */
enum class PixelFormat : int32_t {
    // -------------------------------------------------------------------------
    // RGB格式 - 直接颜色
    // -------------------------------------------------------------------------
    /**
     * RGB 565 - 16位色深
     * 每个像素2字节：R(5位) + G(6位) + B(5位)
     * 适用于：低性能设备、对色彩要求不高的场景
     *
     * 【Android类比】PixelFormat.RGB_565
     */
    RGB_565 = 1,

    /**
     * RGBA 8888 - 32位色深（最常用）
     * 每个像素4字节：R(8位) + G(8位) + B(8位) + A(8位)
     * 适用于：大多数应用场景、UI渲染
     *
     * 【Android类比】PixelFormat.RGBA_8888
     */
    RGBA_8888 = 5,

    /**
     * RGBX 8888 - 32位色深，忽略Alpha
     * 每个像素4字节：R(8位) + G(8位) + B(8位) + X(保留)
     *
     * 【Android类比】PixelFormat.RGBX_8888
     */
    RGBX_8888 = 4,

    /**
     * BGRA 8888 - 32位色深，字节顺序相反
     * 每个像素4字节：B(8位) + G(8位) + R(8位) + A(8位)
     * 适用于：某些Windows系统兼容
     *
     * 【Android类比】PixelFormat.BGRA_8888
     */
    BGRA_8888 = 6,

    // -------------------------------------------------------------------------
    // YUV格式 - 亮度色度分离
    // -------------------------------------------------------------------------
    /**
     * YUV 420 SP - NV12格式
 * Y平面完整，UV平面交错存储
     * 适用于：视频编码、硬件编码器输入
     *
     * 【Android类比】ImageFormat.NV21 (YVU420SP)
     */
    YUV_420_SP = 2,

    /**
     * YUV 420 P - I420格式
     * Y、U、V平面分别存储
     * 适用于：视频处理、软件编码
     *
     * 【Android类比】ImageFormat.YUV_420_888
     */
    YUV_420_P = 3
};

// ============================================================================
// VideoConfig - 视频配置结构体
// ============================================================================
/**
 * @brief 视频渲染配置参数
 *
 * 【设计原则：值对象模式 (Value Object)】
 * - 不可变对象（通过const方法保证）
 * - 通过值传递，不依赖身份
 * - 相同的配置值视为相等
 *
 * 【新人学习笔记】
 * - "值对象"：关注对象的值而不是身份
 * - 例如：两个相同配置的VideoConfig被视为相等
 * - "struct vs class"：C++中struct默认public，class默认private
 *
 * 【Android类比】
 * 类似于Java的Record或Kotlin的Data Class
 */
struct VideoConfig {
    // =========================================================================
    // 基本配置参数
    // =========================================================================

    /**
     * @brief 视频宽度（像素）
     *
     * 【常见分辨率】
     * - 640:  VGA (640x480)
     * - 720:  HD (1280x720)
     * - 1080: FHD (1920x1080)
     * - 2160: 4K (3840x2160)
     */
    int32_t width;

    /**
     * @brief 视频高度（像素）
     *
     * 【常见分辨率】
     * - 480:  VGA (640x480)
     * - 720:  HD (1280x720)
     * - 1080: FHD (1920x1080)
     * - 2160: 4K (3840x2160)
     */
    int32_t height;

    /**
     * @brief 目标帧率（FPS - Frames Per Second）
     *
     * 【常见帧率】
     * - 15: 低帧率，节省性能
     * - 24: 电影帧率
     * - 30: 标准视频帧率（最常用）
     * - 60: 高帧率，流畅体验
     * - 120: 超高帧率，游戏应用
     */
    int32_t fps;

    /**
     * @brief 像素格式
     *
     * 【选择建议】
     * - RGBA_8888: 通用场景，兼容性最好
     * - RGB_565: 性能敏感场景
     * - YUV_420_SP: 视频编码场景
     */
    PixelFormat format;

    // =========================================================================
    // 扩展配置参数（可选）
    // =========================================================================

    /**
     * @brief 是否使用硬件加速
     *
     * 【默认值】true
     * 硬件加速可以显著提升渲染性能
     */
    bool useHardwareAcceleration;

    /**
     * @brief 缓冲区队列大小
     *
     * 【默认值】3
     * - 1: 最小延迟，可能丢帧
     * - 3: 平衡延迟和流畅度（推荐）
     * - 5: 最大流畅度，延迟较高
     */
    int32_t bufferCount;

    // =========================================================================
    // 构造函数 - 默认参数
    // =========================================================================

    /**
     * @brief 默认构造函数
     *
     * 【默认配置】VGA分辨率，30fps，RGBA格式
     * 适用于大多数场景
     */
    VideoConfig()
        : width(640)
        , height(480)
        , fps(30)
        , format(PixelFormat::RGBA_8888)
        , useHardwareAcceleration(true)
        , bufferCount(3) {
    }

    /**
     * @brief 完整构造函数
     *
     * @param w 宽度
     * @param h 高度
     * @param f 帧率
     * @param fmt 像素格式
     */
    VideoConfig(int32_t w, int32_t h, int32_t f, PixelFormat fmt)
        : width(w)
        , height(h)
        , fps(f)
        , format(fmt)
        , useHardwareAcceleration(true)
        , bufferCount(3) {
    }

    // =========================================================================
    // 工具方法 - 预设配置
    // =========================================================================

    /**
     * @brief 创建VGA配置 (640x480)
     *
     * 【设计原则：静态工厂方法】
     * 提供有意义的命名方法，返回预设配置
     *
     * @return VGA配置
     */
    static VideoConfig VGA() {
        return VideoConfig(640, 480, 30, PixelFormat::RGBA_8888);
    }

    /**
     * @brief 创建HD配置 (1280x720)
     *
     * @return HD配置
     */
    static VideoConfig HD() {
        return VideoConfig(1280, 720, 30, PixelFormat::RGBA_8888);
    }

    /**
     * @brief 创建全高清配置 (1920x1080)
     *
     * @return 全高清配置
     */
    static VideoConfig FullHD() {
        return VideoConfig(1920, 1080, 30, PixelFormat::RGBA_8888);
    }

    /**
     * @brief 创建高帧率配置 (1280x720 @ 60fps)
     *
     * @return 高帧率配置
     */
    static VideoConfig HighFPS() {
        return VideoConfig(1280, 720, 60, PixelFormat::RGBA_8888);
    }

    // =========================================================================
    // 工具方法 - 配置验证
    // =========================================================================

    /**
     * @brief 验证配置是否有效
     *
     * 【设计原则：防御式编程】
     * 在使用配置前进行验证，避免无效配置导致崩溃
     *
     * @return true 配置有效，false 配置无效
     */
    bool IsValid() const {
        // 【设计原则：无环依赖原则 ADP】
        // 验证逻辑内聚在配置对象中
        return width > 0 && height > 0 && fps > 0 && fps <= 120;
    }

    /**
     * @brief 计算每帧数据大小（字节）
     *
     * @return 每帧数据大小
     */
    int32_t GetFrameSize() const {
        // 【新人学习笔记】
        // RGBA格式每个像素4字节
        // YUV格式大约1.5字节（Y满分辨率，UV半分辨率）
        switch (format) {
            case PixelFormat::RGB_565:
                return width * height * 2;  // 2字节每像素
            case PixelFormat::RGBA_8888:
            case PixelFormat::RGBX_8888:
            case PixelFormat::BGRA_8888:
                return width * height * 4;  // 4字节每像素
            case PixelFormat::YUV_420_SP:
            case PixelFormat::YUV_420_P:
                return width * height * 3 / 2;  // 1.5字节每像素
            default:
                return width * height * 4;  // 默认RGBA
        }
    }

    // =========================================================================
    // 运算符重载 - 方便使用
    // =========================================================================

    /**
     * @brief 相等比较运算符
     *
     * @param other 另一个配置
     * @return true 配置相同，false 配置不同
     */
    bool operator==(const VideoConfig& other) const {
        return width == other.width &&
               height == other.height &&
               fps == other.fps &&
               format == other.format;
    }

    /**
     * @brief 不等比较运算符
     */
    bool operator!=(const VideoConfig& other) const {
        return !(*this == other);
    }
};

// ============================================================================
// 常用预设配置（全局常量）
// ============================================================================
/**
 * 【设计原则：共同复用原则 CRP】
 * 定义全局常量配置，便于在项目中复用
 */
namespace ConfigPresets {
    /**
     * @brief VGA预设配置
     */
    const VideoConfig kVGA = VideoConfig::VGA();

    /**
     * @brief HD预设配置
     */
    const VideoConfig kHD = VideoConfig::HD();

    /**
     * @brief 全高清预设配置
     */
    const VideoConfig kFullHD = VideoConfig::FullHD();

    /**
     * @brief 高帧率预设配置
     */
    const VideoConfig kHighFPS = VideoConfig::HighFPS();
}

} // namespace core
} // namespace camera_stream

#endif // CAMERA_STREAM_VIDEO_CONFIG_H
