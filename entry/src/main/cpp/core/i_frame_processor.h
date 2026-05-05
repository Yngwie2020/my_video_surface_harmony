/**
 * ============================================================================
 * IFrameProcessor.h - 帧处理器接口
 * ============================================================================
 *
 * 【设计原则：依赖倒置原则 DIP】
 * - 高层模块（FilterChain, AlgoProcessor）依赖此抽象接口
 * - 低层模块（具体滤镜、算法）实现此接口
 * - 接口稳定，实现可变
 *
 * 【设计原则：接口隔离原则 ISP】
 * - 只定义帧处理的核心方法
 * - 不包含无关的配置、生命周期方法
 *
 * 【新人学习笔记】
 * - "纯虚函数"：没有实现的虚函数，用 "= 0" 标记
 * - "抽象类"：包含纯虚函数的类，不能直接实例化
 * - "接口"：只有纯虚函数的抽象类
 *
 * 【Android 类比】
 * 类似于 Android 的 Camera.PreviewCallback 或 OpenGL 的 Renderer 接口
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_IFRAME_PROCESSOR_H
#define CAMERA_STREAM_IFRAME_PROCESSOR_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <limits>

namespace camera_stream {
namespace core {

// ============================================================================
// 前向声明
// ============================================================================
/**
 * @brief 帧数据结构
 *
 * 【设计原则：值对象模式】
 * - 轻量级数据结构
 * - 通过值传递
 * - 不包含复杂逻辑
 */
struct FrameData {
    /** 图像数据指针（RGBA 格式） */
    const uint8_t* data;

    /** 图像宽度 */
    int width;

    /** 图像高度 */
    int height;

    /** 每行字节数（可能包含 padding） */
    int stride;

    /** 时间戳（微秒） */
    int64_t timestamp;

    /** 帧序号 */
    uint64_t frameNumber;

    /**
     * @brief 构造函数
     */
    FrameData()
        : data(nullptr)
        , width(0)
        , height(0)
        , stride(0)
        , timestamp(0)
        , frameNumber(0) {}

    /**
     * @brief 完整构造函数
     */
    FrameData(const uint8_t* d, int w, int h, int s = 0, int64_t t = 0, uint64_t n = 0)
        : data(d)
        , width(w)
        , height(h)
        , stride(s > 0 ? s : w * 4)  // RGBA 默认 4 字节/像素
        , timestamp(t)
        , frameNumber(n) {}

    /**
     * @brief 获取像素总数
     */
    int GetPixelCount() const {
        return width * height;
    }

    /**
     * @brief 获取数据总大小（字节）
     */
    size_t GetDataSize() const {
        return static_cast<size_t>(height) * stride;
    }

    /**
     * @brief 验证数据有效性
     */
    bool IsValid() const {
        return data != nullptr && width > 0 && height > 0 && stride > 0;
    }
};

// ============================================================================
// 处理结果枚举
// ============================================================================
/**
 * @brief 帧处理结果
 *
 * 【设计原则：无环依赖原则 ADP】
 * 使用枚举代替魔法数字或布尔值
 * 提供更丰富的状态信息
 */
enum class ProcessResult : int32_t {
    /** 处理成功 */
    kSuccess = 0,

    /** 处理失败 */
    kFailed = -1,

    /** 数据无效 */
    kInvalidData = -2,

    /** 不支持的操作 */
    kNotSupported = -3,

    /** 资源不足（内存、线程等） */
    kResourceExhausted = -4,

    /** 跳过处理（如条件不满足） */
    kSkipped = 1
};

// ============================================================================
// 帧处理器接口
// ============================================================================
/**
 * @brief 帧处理器接口
 *
 * 【设计模式：策略模式 Strategy Pattern】
 * - 定义帧处理算法族
 * - 具体策略可以互换
 * - 策略可独立变化
 *
 * 【设计原则：依赖倒置 DIP】
 * - 这是核心抽象
 * - 所有帧处理组件都实现此接口
 * - 调用方只依赖接口，不依赖具体实现
 *
 * 【使用场景】
 * - 滤镜（Filter）
 * - 算法处理（Algorithm）
 * - 格式转换（Converter）
 * - 任何对单帧图像的操作
 *
 * 【线程安全】
 * - 接口本身不保证线程安全
 * - 实现类需要根据使用场景决定是否加锁
 * - 推荐实现为无状态或线程安全
 *
 * 【新人学习笔记】
 * - "= 0" 表示纯虚函数，必须由子类实现
 * - "virtual" 表示虚函数，支持运行时多态
 * - "~IFrameProcessor() = default" 使用默认析构函数
 */
class IFrameProcessor {
public:
    // =========================================================================
    // 虚析构函数（必须）
    // =========================================================================
    /**
     * @brief 虚析构函数
     *
     * 【新人学习笔记 - 为什么需要虚析构？】
     * - 当通过基类指针删除派生类对象时
     * - 如果析构函数不是虚函数，只会调用基类析构
     * - 这会导致派生类资源泄漏
     *
     * 【示例】
     * ```cpp
     * IFrameProcessor* processor = new GrayscaleFilter();
     * delete processor;  // 如果析构不是虚的，~GrayscaleFilter() 不会被调用！
     * ```
     *
     * 【 "= default" 的含义】
     * - 使用编译器生成的默认实现
     * - 比空实现 {} 更明确表达意图
     */
    virtual ~IFrameProcessor() = default;

    // =========================================================================
    // 核心处理方法
    // =========================================================================
    /**
     * @brief 处理一帧数据
     *
     * 【语义契约】
     * - 输入：const FrameData& - 只读输入
     * - 输出：uint8_t* - 可写输出缓冲区
     * - 输入和输出可以是同一地址（原地处理）
     * - 也可以是不同地址（需要拷贝）
     *
     * 【实现要点】
     * 1. 验证输入数据有效性
     * 2. 执行处理逻辑
     * 3. 返回处理结果
     *
     * 【性能考虑】
     * - 避免不必要的内存分配
     * - 优先使用原地处理
     * - 考虑 SIMD 优化
     *
     * @param input 输入帧数据（只读）
     * @param output 输出缓冲区（可写）
     * @return ProcessResult 处理结果
     *
     * 【线程安全】
     * - 可从任意线程调用
     * - 实现类负责保证线程安全（如果需要）
     */
    virtual ProcessResult Process(const FrameData& input, uint8_t* output) = 0;

    // =========================================================================
    // 元数据方法
    // =========================================================================
    /**
     * @brief 获取处理器名称
     *
     * 【用途】
     * - 日志输出
     * - 调试信息
     * - 性能分析
     *
     * @return 处理器名称（如 "GrayscaleFilter"）
     */
    virtual std::string GetName() const = 0;

    /**
     * @brief 获取处理器描述
     *
     * @return 详细描述
     */
    virtual std::string GetDescription() const {
        return GetName();
    }

    // =========================================================================
    // 配置方法（可选）
    // =========================================================================
    /**
     * @brief 设置参数
     *
     * 【设计原则：开放封闭原则 OCP】
     * - 对扩展开放：支持参数配置
     * - 对修改封闭：不需要修改代码
     *
     * @param key 参数名
     * @param value 参数值
     * @return true 设置成功，false 不支持的参数
     */
    virtual bool SetParameter(const std::string& key, double value) {
        (void)key;
        (void)value;
        return false;  // 默认不支持参数
    }

    /**
     * @brief 获取参数
     *
     * @param key 参数名
     * @return 参数值，不支持时返回 NaN
     */
    virtual double GetParameter(const std::string& key) const {
        (void)key;
        return std::numeric_limits<double>::quiet_NaN();
    }

    /**
     * @brief 重置为默认状态
     *
     * 【用途】
     * - 清除缓存
     * - 重置参数
     * - 释放临时资源
     */
    virtual void Reset() {
        // 默认空实现
    }

    // =========================================================================
    // 生命周期方法（可选）
    // =========================================================================
    /**
     * @brief 初始化处理器
     *
     * @return true 成功，false 失败
     */
    virtual bool Initialize() {
        return true;  // 默认不需要初始化
    }

    /**
     * @brief 释放资源
     */
    virtual void Release() {
        // 默认空实现
    }

protected:
    /**
     * @brief 受保护的构造函数
     *
     * 【设计原则】
     * - 接口不应该被直接实例化
     * - 使用 protected 允许派生类调用
     */
    IFrameProcessor() = default;

    // 禁止拷贝
    IFrameProcessor(const IFrameProcessor&) = delete;
    IFrameProcessor& operator=(const IFrameProcessor&) = delete;
};

// ============================================================================
// 智能指针类型别名
// ============================================================================
/**
 * @brief 帧处理器智能指针类型
 *
 * 【新人学习笔记】
 * - "using" 是 C++11 的类型别名语法
 * - 等价于 typedef，但更清晰
 * - shared_ptr：共享所有权，引用计数归零时释放
 */
using FrameProcessorPtr = std::shared_ptr<IFrameProcessor>;

/**
 * @brief 常量帧处理器智能指针类型
 */
using ConstFrameProcessorPtr = std::shared_ptr<const IFrameProcessor>;

} // namespace core
} // namespace camera_stream

#endif // CAMERA_STREAM_IFRAME_PROCESSOR_H
