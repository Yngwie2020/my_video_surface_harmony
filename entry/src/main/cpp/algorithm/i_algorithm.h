/**
 * ============================================================================
 * IAlgorithm.h - 算法处理器接口
 * ============================================================================
 *
 * 【设计原则：依赖倒置原则 DIP】
 * - AlgoProcessor 依赖此抽象接口
 * - 具体算法（FaceDetector, SuperResolution 等）实现此接口
 * - 接口稳定，实现可扩展
 *
 * 【设计原则：接口隔离原则 ISP】
 * - 只定义算法处理相关的方法
 * - 继承 IFrameProcessor 获得基础处理能力
 * - 添加算法特定的功能
 *
 * 【设计模式：策略模式】
 * - 不同的算法实现不同的处理策略
 * - 可以在运行时切换算法
 * - 算法可以独立测试和优化
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_IALGORITHM_H
#define CAMERA_STREAM_IALGORITHM_H

#include "../core/i_frame_processor.h"
#include <string>
#include <vector>
#include <memory>

namespace camera_stream {
namespace algorithm {

// 导入核心类型
using core::FrameData;
using core::ProcessResult;
using core::IFrameProcessor;

// ============================================================================
// 算法结果结构
// ============================================================================
/**
 * @brief 算法处理结果
 *
 * 【设计原则：值对象模式】
 * - 封装算法处理的结果数据
 * - 不包含复杂逻辑
 * - 支持多种结果类型
 */
struct AlgorithmResult {
    /** 是否成功 */
    bool success;

    /** 置信度（0.0 - 1.0） */
    float confidence;

    /** 处理延迟（毫秒） */
    double latencyMs;

    /** 额外数据（如检测框、关键点等） */
    std::vector<uint8_t> extraData;

    /** 错误信息 */
    std::string errorMessage;

    /**
     * @brief 创建成功结果
     */
    static AlgorithmResult Success(float conf = 1.0f, double latency = 0.0) {
        return AlgorithmResult{true, conf, latency, {}, ""};
    }

    /**
     * @brief 创建失败结果
     */
    static AlgorithmResult Failure(const std::string& error) {
        return AlgorithmResult{false, 0.0f, 0.0, {}, error};
    }
};

// ============================================================================
// 算法类型枚举
// ============================================================================
/**
 * @brief 算法类型
 *
 * 【用途】
 * - 算法分类
 * - UI 显示
 * - 性能监控
 */
enum class AlgorithmType : int32_t {
    /** 未知类型 */
    kUnknown = 0,

    /** 人脸检测 */
    kFaceDetection = 1,

    /** 人脸识别 */
    kFaceRecognition = 2,

    /** 目标检测 */
    kObjectDetection = 3,

    /** 目标跟踪 */
    kObjectTracking = 4,

    /** 图像分割 */
    kSegmentation = 5,

    /** 超分辨率 */
    kSuperResolution = 6,

    /** 风格迁移 */
    kStyleTransfer = 7,

    /** 背景虚化 */
    kBackgroundBlur = 8,

    /** 自定义 */
    kCustom = 99
};

// ============================================================================
// 算法接口
// ============================================================================
/**
 * @brief 算法处理器接口
 *
 * 【设计模式：策略模式】
 * - 封装不同的计算机视觉算法
 * - 可以在运行时切换
 * - 独立测试和优化
 *
 * 【与 IFilter 的区别】
 * - IFilter：像素级处理，原地修改图像
 * - IAlgorithm：语义级处理，输出分析结果
 *
 * 【使用场景】
 * - 人脸检测/识别
 * - 目标检测/跟踪
 * - 图像分割
 * - 超分辨率
 * - 风格迁移
 *
 * 【线程安全】
 * - 接口本身不保证线程安全
 * - 实现类需要根据使用场景决定
 *
 * 【新人学习笔记】
 * - 算法通常需要初始化（加载模型）
 * - 处理可能较耗时，建议异步
 * - 结果可能包含额外的元数据
 */
class IAlgorithm : public core::IFrameProcessor {
public:
    // =========================================================================
    // 析构函数
    // =========================================================================
    virtual ~IAlgorithm() = default;

    // =========================================================================
    // 核心处理方法
    // =========================================================================
    /**
     * @brief 处理一帧数据
     *
     * 【语义契约】
     * - 算法处理可能不修改原图
     * - 输出可以与输入相同
     * - 主要结果通过 GetResult() 获取
     *
     * @param input 输入帧数据
     * @param output 输出缓冲区（可为 nullptr）
     * @return ProcessResult 处理结果
     */
    ProcessResult Process(const core::FrameData& input, uint8_t* output) override = 0;

    // =========================================================================
    // 算法特定方法
    // =========================================================================
    /**
     * @brief 获取算法类型
     *
     * @return 算法类型
     */
    virtual AlgorithmType GetAlgorithmType() const {
        return AlgorithmType::kUnknown;
    }

    /**
     * @brief 获取算法类型字符串
     *
     * @return 类型字符串
     */
    virtual std::string GetAlgorithmTypeString() const {
        return "unknown";
    }

    /**
     * @brief 获取最新处理结果
     *
     * 【注意】
     * - 结果在每次 Process 后更新
     * - 线程安全需要注意
     *
     * @return 算法结果
     */
    virtual AlgorithmResult GetResult() const {
        return lastResult_;
    }

    // =========================================================================
    // 模型管理
    // =========================================================================
    /**
     * @brief 加载模型
     *
     * 【调用时机】
     * - 首次使用前
     * - 切换模型时
     *
     * @param modelPath 模型文件路径
     * @return true 成功，false 失败
     */
    virtual bool LoadModel(const std::string& modelPath) {
        (void)modelPath;
        return false;  // 默认不支持
    }

    /**
     * @brief 获取模型路径
     *
     * @return 模型路径
     */
    virtual std::string GetModelPath() const {
        return "";
    }

    /**
     * @brief 检查模型是否已加载
     *
     * @return true 已加载，false 未加载
     */
    virtual bool IsModelLoaded() const {
        return true;  // 默认假定已加载
    }

    // =========================================================================
    // 性能监控
    // =========================================================================
    /**
     * @brief 获取平均处理时间（毫秒）
     *
     * @return 平均处理时间
     */
    virtual double GetAverageProcessingTimeMs() const {
        return 0.0;
    }

    /**
     * @brief 获取帧率
     *
     * @return FPS
     */
    virtual double GetFps() const {
        return 0.0;
    }

    // =========================================================================
    // 配置方法
    // =========================================================================
    /**
     * @brief 设置置信度阈值
     *
     * @param threshold 阈值（0.0 - 1.0）
     * @return true 成功，false 不支持
     */
    virtual bool SetConfidenceThreshold(float threshold) {
        (void)threshold;
        return false;
    }

    /**
     * @brief 获取置信度阈值
     *
     * @return 阈值
     */
    virtual float GetConfidenceThreshold() const {
        return 0.5f;
    }

    /**
     * @brief 设置输入尺寸
     *
     * 【用途】
     * - 某些算法需要固定输入尺寸
     * - 可以在这里自动缩放
     *
     * @param width 宽度
     * @param height 高度
     * @return true 成功，false 不支持
     */
    virtual bool SetInputSize(int width, int height) {
        (void)width;
        (void)height;
        return false;
    }

protected:
    /**
     * @brief 受保护的构造函数
     */
    IAlgorithm() = default;

    /**
     * @brief 最后的处理结果
     *
     * 【设计原则】
     * - 保存最新结果供查询
     * - 使用 mutable 允许在 const 方法中修改
     */
    mutable AlgorithmResult lastResult_;

private:
    // 禁止拷贝
    IAlgorithm(const IAlgorithm&) = delete;
    IAlgorithm& operator=(const IAlgorithm&) = delete;
};

// ============================================================================
// 智能指针类型别名
// ============================================================================
using AlgorithmPtr = std::shared_ptr<IAlgorithm>;
using ConstAlgorithmPtr = std::shared_ptr<const IAlgorithm>;

} // namespace algorithm
} // namespace camera_stream

#endif // CAMERA_STREAM_IALGORITHM_H
