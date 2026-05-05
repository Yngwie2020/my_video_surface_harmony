/**
 * ============================================================================
 * consumer_surface_wrapper.h - ConsumerSurface封装
 * ============================================================================
 *
 * 【功能说明】
 * 封装OH_NativeImage (ConsumerSurface) API，用于从相机获取帧数据
 *
 * 【使用流程】
 * 1. Create() - 创建ConsumerSurface
 * 2. GetSurfaceId() - 获取surfaceId，用于相机PreviewOutput
 * 3. 相机启动后，AcquireFrame() - 获取帧数据
 * 4. ProcessFrame() - 处理帧数据
 * 5. Release() - 释放资源
 *
 * ============================================================================
 */

#ifndef ENTRY_SDK_CONSUMER_SURFACE_WRAPPER_H_
#define ENTRY_SDK_CONSUMER_SURFACE_WRAPPER_H_

#include <memory>
#include <string>
#include <functional>
#include <thread>
#include <mutex>
#include <atomic>
#include "log.h"

// 前向声明HarmonyOS类型
// 注意：NativeWindowBuffer 在 native_image.h 中定义为 OHNativeWindowBuffer
struct NativeWindowBuffer;  // native_image.h 中的原始名称
typedef struct NativeWindowBuffer OHNativeWindowBuffer;  // 与 native_image.h 一致
struct OH_NativeImage;

// 前向声明项目内部类型
class FrameProcessorPipeline;
// 暂时移除OHNativeWindowWrapper以避免头文件冲突

namespace camera_stream {
namespace sdk {

// ============================================================================
// 前向声明
// ============================================================================
class FrameProcessorPipeline;
class OHNativeWindowWrapper;

// ============================================================================
// 帧数据结构
// ============================================================================
struct FrameData {
    const uint8_t* data;   // 像素数据指针（只读）
    int32_t width;          // 宽度
    int32_t height;         // 高度
    int32_t stride;         // 行跨度
    int32_t format;         // 格式
    int64_t timestamp;      // 时间戳（微秒）
    size_t dataSize;        // 数据大小

    FrameData() : data(nullptr), width(0), height(0), stride(0),
                    format(0), timestamp(0), dataSize(0) {}
};

// ============================================================================
// ConsumerSurfaceWrapper - ConsumerSurface封装类
// ============================================================================
class ConsumerSurfaceWrapper {
public:
    // 帧回调类型
    using FrameCallback = std::function<void(const FrameData& frame)>;

    /**
     * @brief 创建ConsumerSurfaceWrapper实例
     * @param width 图像宽度
     * @param height 图像高度
     * @return 智能指针指向创建的实例
     */
    static std::shared_ptr<ConsumerSurfaceWrapper> Create(int width, int height);

    /**
     * @brief 获取surfaceId
     * @return surfaceId，用于传递给相机PreviewOutput
     */
    uint64_t GetSurfaceId() const { return surfaceId_; }

    /**
     * @brief 获取surfaceId字符串
     * @return surfaceId的字符串表示
     */
    std::string GetSurfaceIdString() const { return surfaceIdString_; }

    /**
     * @brief 启动帧获取循环
     */
    void StartAcquisition();

    /**
     * @brief 停止帧获取循环
     */
    void StopAcquisition();

    /**
     * @brief 设置帧回调
     * @param callback 帧数据回调函数
     */
    void SetFrameCallback(FrameCallback callback) { frameCallback_ = callback; }

    /**
     * @brief 是否有效
     * @return true如果ConsumerSurface已创建并配置
     */
    bool IsValid() const { return consumerSurface_ != nullptr; }

    /**
     * @brief 设置帧处理器
     * @param processor 帧处理器指针
     */
    void SetFrameProcessor(FrameProcessorPipeline* processor) { frameProcessor_ = processor; }

    /**
     * @brief 设置渲染目标
     * @param renderer 渲染器指针
     */
    void SetRenderTarget(std::shared_ptr<OHNativeWindowWrapper> renderer) { renderTarget_ = renderer; }

    /**
     * @brief 释放资源
     */
    void Release();

    /**
     * @brief 析构函数
     */
    ~ConsumerSurfaceWrapper();

protected:
    ConsumerSurfaceWrapper(int width, int height);

    bool Initialize();
    void AcquisitionLoop();
    void ProcessAcquiredBuffer(OHNativeWindowBuffer* buffer);

private:
    int width_;
    int height_;
    uint64_t surfaceId_;
    std::string surfaceIdString_;

    OH_NativeImage* consumerSurface_;

    std::atomic<bool> acquiring_;
    std::unique_ptr<std::thread> acquisitionThread_;

    FrameCallback frameCallback_;
    FrameProcessorPipeline* frameProcessor_;
    std::shared_ptr<OHNativeWindowWrapper> renderTarget_;

    mutable std::mutex mutex_;
};

} // namespace sdk
} // namespace camera_stream

#endif // ENTRY_SDK_CONSUMER_SURFACE_WRAPPER_H_
