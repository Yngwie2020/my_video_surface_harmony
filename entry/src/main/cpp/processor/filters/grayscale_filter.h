/**
 * ============================================================================
 * GrayscaleFilter.h - 黑白滤镜
 * ============================================================================
 *
 * 【设计原则：单一职责原则 SRP】
 * - 只负责黑白滤镜效果
 * - 不包含其他滤镜逻辑
 *
 * 【设计原则：依赖倒置原则 DIP】
 * - 实现 IFilter 接口
 * - 可作为 FilterChain 的一部分
 *
 * 【算法说明】
 * 使用加权灰度转换公式：
 * Gray = 0.299 * R + 0.587 * G + 0.114 * B
 *
 * 这符合人眼对不同颜色的敏感度。
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_GRAYSCALE_FILTER_H
#define CAMERA_STREAM_GRAYSCALE_FILTER_H

#include "../i_filter.h"
#include <cstdint>

namespace camera_stream {
namespace processor {

// ============================================================================
// 黑白滤镜
// ============================================================================
/**
 * @brief 黑白滤镜
 *
 * 【设计模式：策略模式具体实现】
 * - 实现特定的图像处理策略
 * - 可与其他滤镜互换
 *
 * 【性能优化】
 * - 使用定点数运算（乘以 256 后右移）
 * - 支持参数化（强度可调）
 * - 线程安全
 *
 * 【使用示例】
 * ```cpp
 * auto filter = std::make_shared<GrayscaleFilter>();
 * filter->SetParameter("intensity", 0.8);  // 80% 黑白效果
 * ```
 */
class GrayscaleFilter : public IFilter {
public:
    // =========================================================================
    // 工厂方法
    // =========================================================================
    /**
     * @brief 创建黑白滤镜
     */
    static std::shared_ptr<GrayscaleFilter> Create();

    /**
     * @brief 创建带强度的黑白滤镜
     *
     * @param intensity 强度（0.0 - 1.0）
     */
    static std::shared_ptr<GrayscaleFilter> Create(float intensity);

    // =========================================================================
    // IFilter 实现
    // =========================================================================
    ProcessResult Process(const FrameData& input, uint8_t* output) override;

    std::string GetName() const override {
        return "GrayscaleFilter";
    }

    std::string GetType() const override {
        return "color";
    }

    std::string GetDescription() const override {
        return "Converts image to grayscale (black and white)";
    }

    // =========================================================================
    // 参数管理
    // =========================================================================
    bool SetParameter(const std::string& key, double value) override;
    double GetParameter(const std::string& key) const override;

    std::vector<std::string> GetSupportedParameters() const override {
        return {"intensity"};
    }

    std::string GetParameterInfo(const std::string& key) const override;

    // =========================================================================
    // 析构函数
    // =========================================================================
    ~GrayscaleFilter() override = default;

protected:
    /**
     * @brief 构造函数
     */
    GrayscaleFilter();

    /**
     * @brief 构造函数（带强度）
     */
    explicit GrayscaleFilter(float intensity);

private:
    // =========================================================================
    // 处理实现
    // =========================================================================

    /**
     * @brief 处理一行像素
     *
     * @param input 输入像素（RGBA）
     * @param output 输出像素（RGBA）
     * @param width 像素数量
     */
    void ProcessRow(const uint8_t* input, uint8_t* output, int width);

    /**
     * @brief 计算灰度值
     *
     * @param r 红色
     * @param g 绿色
     * @param b 蓝色
     * @return 灰度值
     */
    static inline uint8_t CalculateGray(uint8_t r, uint8_t g, uint8_t b);

    // =========================================================================
    // 成员变量
    // =========================================================================

    /** 强度（0.0 - 1.0） */
    float intensity_;

    /** 强度定点数（intensity * 256） */
    int intensityFixed_;

    // 加权系数（ITU-R BT.601）定点数
    static constexpr int KR = 77;   // 0.299 * 256
    static constexpr int KG = 150;  // 0.587 * 256
    static constexpr int KB = 29;   // 0.114 * 256
};

// ============================================================================
// 智能指针类型别名
// ============================================================================
using GrayscaleFilterPtr = std::shared_ptr<GrayscaleFilter>;

} // namespace processor
} // namespace camera_stream

#endif // CAMERA_STREAM_GRAYSCALE_FILTER_H
