/**
 * ============================================================================
 * icamera_surface.h - 相机Surface抽象接口
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义了相机Surface的抽象接口，是整个渲染层的核心契约。
 *
 * 【设计原则应用】
 * 1. 【接口隔离原则 ISP】
 *    - 接口只定义必要的方法：init、render、stop、release
 *    - 客户端不依赖它不使用的方法
 *
 * 2. 【依赖倒置原则 DIP】
 *    - 高层模块依赖抽象接口，不依赖具体实现
 *    - CameraRenderer 依赖 ICameraSurface 接口
 *    - 具体实现（OHNativeWindowSurface、MockSurface）实现此接口
 *
 * 3. 【单一职责原则 SRP】
 *    - 接口只负责Surface的生命周期和渲染
 *    - 不包含相机采集、图像处理等其他职责
 *
 * 4. 【开放封闭原则 OCP】
 *    - 对扩展开放：可以添加新的Surface实现（如OpenGLSurface）
 *    - 对修改封闭：不需要修改现有代码
 *
 * 5. 【里氏替换原则 LSP】
 *    - 所有实现类都可以替换接口使用
 *    - 子类不改变接口的行为契约
 *
 * 【Android类比】
 * 类似于Android的Surface接口定义：
 * ```java
 * public interface ISurface {
 *     void init(int width, int height);
 *     void drawFrame(ByteBuffer data);
 *     void release();
 * }
 * ```
 *
 * 【新人学习笔记】
 * - "抽象接口"：只定义方法签名，不包含实现
 * - "契约"：接口规定了实现者必须遵守的规则
 * - "纯虚函数"：C++中的抽象方法，用 "= 0" 标记
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_ICAMERA_SURFACE_H
#define CAMERA_STREAM_ICAMERA_SURFACE_H

#include <cstdint>
#include <memory>
// 【新人学习笔记】
// - 需要包含NAPI头文件，因为接口使用了napi_env类型
// - napi_env是NAPI环境指针，类似Android JNI的JNIEnv*
#include <napi/native_api.h>

namespace camera_stream {
namespace core {

// ============================================================================
// 前向声明 - 减少编译依赖
// ============================================================================
/**
 * 【设计原则：无环依赖原则 ADP】
 * 使用前向声明避免循环依赖
 * VideoConfig 在独立的头文件中定义，这里只声明
 */
struct VideoConfig;

// ============================================================================
// ICameraSurface - 相机Surface抽象接口
// ============================================================================
/**
 * @brief 相机渲染Surface的抽象接口
 *
 * 【设计模式】策略模式 (Strategy Pattern)
 * - 定义渲染策略的抽象
 * - 允许运行时切换不同的渲染实现
 *
 * 【实现类】
 * - OHNativeWindowSurface: 使用OHNativeWindow的真实渲染
 * - MockSurface: 用于测试的模拟渲染
 * - GLSurface: 使用OpenGL ES的渲染实现（未来扩展）
 *
 * 【新人学习笔记】
 * - "纯虚函数"：没有实现体，子类必须实现
 * - "虚析构函数"：确保通过基类指针删除派生类时正确调用派生类析构函数
 * - "= 0"：表示纯虚函数
 * - "override"：C++11关键字，表示重写基类虚函数
 */
class ICameraSurface {
public:
    // ============================================================================
    // 虚析构函数 - 确保正确的多态销毁
    // ============================================================================
    /**
     * @brief 虚析构函数
     *
     * 【为什么需要虚析构函数？】
     * 当通过基类指针删除派生类对象时，如果析构函数不是虚函数，
     * 只有基类的析构函数会被调用，导致派生类资源泄漏。
     *
     * 【新人学习笔记】
     * ```cpp
     * // 错误示例（没有虚析构函数）
     * ICameraSurface* surface = new OHNativeWindowSurface();
     * delete surface;  // 只调用 ICameraSurface::~ICameraSurface()
     *                  // OHNativeWindowSurface 的析构函数不会被调用！
     *
     * // 正确示例（有虚析构函数）
     * ICameraSurface* surface = new OHNativeWindowSurface();
     * delete surface;  // 先调用 OHNativeWindowSurface::~OHNativeWindowSurface()
     *                  // 再调用 ICameraSurface::~ICameraSurface()
     * ```
     *
     * 【Android类比】
     * 类似于Java中所有类默认继承Object，且可以被GC正确回收
     */
    virtual ~ICameraSurface() = default;

    // ============================================================================
    // 初始化方法 - 创建渲染资源
    // ============================================================================
    /**
     * @brief 初始化Surface
     *
     * 【单一职责原则 SRP】
     * 只负责初始化，不包含其他逻辑
     *
     * @param config 视频配置（分辨率、帧率、格式）
     * @return true 初始化成功，false 初始化失败
     *
     * 【新人学习笔记】
     * - "const 引用"：避免拷贝，提高性能
     * - "返回bool"：简单的成功/失败指示
     */
    virtual bool Initialize(const VideoConfig& config) = 0;

    // ============================================================================
    // 渲染方法 - 渲染一帧数据
    // ============================================================================
    /**
     * @brief 渲染一帧视频数据
     *
     * 【接口隔离原则 ISP】
     * 只提供最简单的渲染接口，不暴露复杂的渲染细节
     *
     * @param data 图像数据指针（RGBA格式）
     * @param width 图像宽度
     * @param height 图像高度
     * @param timestamp 时间戳（微秒）
     * @return true 渲染成功，false 渲染失败
     *
     * 【线程安全】
     * 此方法可能从多个线程调用（相机回调线程、渲染线程）
     * 实现类需要保证线程安全
     *
     * 【新人学习笔记】
     * - "uint8_t*"：无符号8位整数指针，用于字节数据
     * - "int64_t"：64位整数，用于时间戳
     * - "const修饰"：表示不会修改data指向的数据
     */
    virtual bool RenderFrame(const uint8_t* data, int width, int height, int64_t timestamp) = 0;

    // ============================================================================
    // 停止方法 - 暂停渲染
    // ============================================================================
    /**
     * @brief 停止渲染
     *
     * 【幂等性设计】
     * 可以多次调用，不会产生副作用
     *
     * 【新人学习笔记】
     * - "幂等性"：多次执行结果相同
     * - 例如：stop() 可以多次调用，不会出错
     */
    virtual void Stop() = 0;

    // ============================================================================
    // 释放方法 - 释放所有资源
    // ============================================================================
    /**
     * @brief 释放Surface资源
     *
     * 【RAII设计原则】
     * 虽然有release方法，但推荐使用智能指针自动管理生命周期
     *
     * 【新人学习笔记】
     * - "RAII"：资源获取即初始化
     * - 利用C++析构函数自动释放资源
     */
    virtual void Release() = 0;

    // ============================================================================
    // 状态查询方法
    // ============================================================================
    /**
     * @brief 检查Surface是否已初始化
     *
     * 【接口隔离原则 ISP】
     * 只提供必要的状态查询，不暴露内部实现细节
     *
     * @return true 已初始化，false 未初始化
     */
    virtual bool IsInitialized() const = 0;

    /**
     * @brief 获取Surface宽度
     *
     * @return Surface宽度（像素）
     */
    virtual int GetWidth() const = 0;

    /**
     * @brief 获取Surface高度
     *
     * @return Surface高度（像素）
     */
    virtual int GetHeight() const = 0;

    /**
     * @brief 获取最后一次错误信息
     *
     * 【接口隔离原则 ISP】
     * 只提供必要的错误信息查询
     *
     * @return 错误信息字符串
     */
    virtual std::string GetLastError() const = 0;
};

// ============================================================================
// 智能指针类型定义 - 简化内存管理
// ============================================================================
/**
 * @brief ICameraSurface 的智能指针类型
 *
 * 【设计原则：组合优于继承原则】
 * 使用组合（智能指针持有）而非继承来管理Surface生命周期
 *
 * 【设计原则：共同复用原则 CRP】
 * 统一使用 shared_ptr 管理 Surface 生命周期，便于在不同模块间复用
 *
 * 【新人学习笔记】
 * - "shared_ptr"：共享所有权智能指针
 * - "使用shared_ptr"：多个对象可以共享同一个Surface
 * - "自动内存管理"：当最后一个引用释放时，对象自动删除
 *
 * 【Android类比】
 * 类似于Java的引用计数，但更安全，自动处理循环引用
 */
using CameraSurfacePtr = std::shared_ptr<ICameraSurface>;

// ============================================================================
// Surface创建工厂接口 - 工厂模式
// ============================================================================
/**
 * @brief Surface工厂接口
 *
 * 【设计模式】工厂方法模式 (Factory Method Pattern)
 * - 将对象创建逻辑封装在工厂类中
 * - 客户端通过工厂获取对象，不需要知道具体实现
 *
 * 【设计原则：开放封闭原则 OCP】
 * - 添加新的Surface实现时，只需添加新的工厂方法
 * - 不需要修改客户端代码
 *
 * 【设计原则：依赖倒置原则 DIP】
 * - 客户端依赖工厂接口，不依赖具体实现
 *
 * 【新人学习笔记】
 * - "工厂模式"：创建对象的模式，解耦创建和使用
 * - "解耦"：降低代码之间的依赖关系
 */
class ISurfaceFactory {
public:
    virtual ~ISurfaceFactory() = default;

    /**
     * @brief 创建OHNativeWindow Surface
     *
     * @param surfaceId XComponent的surfaceId
     * @param env NAPI环境
     * @return Surface智能指针，失败返回nullptr
     */
    virtual CameraSurfacePtr CreateNativeSurface(const std::string& surfaceId, napi_env env) = 0;

    /**
     * @brief 创建模拟Surface（用于测试）
     *
     * @return Surface智能指针
     */
    virtual CameraSurfacePtr CreateMockSurface() = 0;
};

// ============================================================================
// 工厂智能指针类型
// ============================================================================
using SurfaceFactoryPtr = std::shared_ptr<ISurfaceFactory>;

} // namespace core
} // namespace camera_stream

#endif // CAMERA_STREAM_ICAMERA_SURFACE_H
