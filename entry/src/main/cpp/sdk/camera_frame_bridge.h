/**
 * ============================================================================
 * camera_frame_bridge.h - ArkTS与C++层相机帧数据桥接
 * ============================================================================
 *
 * 【功能说明】
 * 提供从ArkTS层接收相机帧数据到C++层的桥接功能
 *
 * 【数据流】
 * ArkTS Camera → YUV帧 → NAPI → C++处理 → OH_NativeWindow渲染
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_CAMERA_FRAME_BRIDGE_H
#define CAMERA_STREAM_CAMERA_FRAME_BRIDGE_H

#include <memory>
#include <string>
#include <stdint.h>
#include <functional>

namespace camera_stream {

// 前向声明
namespace sdk {
class FrameProcessorPipeline;
}

namespace renderer {
class OHNativeWindowWrapper;
}

namespace sdk {

// ============================================================================
// 内部数据结构
// ============================================================================
struct ProcessorData {
    FrameProcessorPipeline* frameProcessor;
};

struct RendererData {
    std::shared_ptr<renderer::OHNativeWindowWrapper> nativeWindowWrapper;
};

// ============================================================================
// 相机帧桥接器
// ============================================================================
/**
 * @brief 相机帧桥接器
 *
 * 【功能】
 * - 从ArkTS层接收相机帧数据
 * - 在C++层处理帧数据（格式转换、滤镜等）
 * - 渲染到Native Window
 *
 * 【使用方式】
 * 1. 调用 Initialize() 初始化桥接器
 * 2. 调用 SetSurface() 设置渲染目标
 * 3. 调用 ProcessFrame() 处理每一帧
 * 4. 调用 Release() 释放资源
 */
class CameraFrameBridge {
public:
    /**
     * @brief 获取桥接器单例
     */
    static CameraFrameBridge& GetInstance();

    /**
     * @brief 初始化桥接器
     *
     * @param width 图像宽度
     * @param height 图像高度
     * @param fps 帧率
     * @return 是否成功
     */
    virtual bool Initialize(int width, int height, int fps);

    /**
     * @brief 设置渲染Surface
     *
     * @param surfaceId XComponent的surfaceId
     * @param env NAPI环境
     * @return 是否成功
     */
    virtual bool SetSurface(const std::string& surfaceId, void* env);

    /**
     * @brief 处理一帧数据（从ArkTS调用）
     *
     * @param data YUV数据（YUV420SP格式）
     * @param width 宽度
     * @param height 高度
     * @param timestamp 时间戳（微秒）
     * @return 是否成功
     */
    virtual bool ProcessFrame(const uint8_t* data, int width, int height, int64_t timestamp);

    /**
     * @brief 启动处理
     */
    virtual void Start();

    /**
     * @brief 停止处理
     */
    virtual void Stop();

    /**
     * @brief 释放资源
     */
    virtual void Release();

    /**
     * @brief 是否已初始化
     */
    virtual bool IsInitialized() const;

    /**
     * @brief 是否正在运行
     */
    virtual bool IsRunning() const;

    /**
     * @brief 设置滤镜启用状态
     *
     * @param filterName 滤镜名称
     * @param enabled 是否启用
     * @return 是否成功
     */
    virtual bool SetFilterEnabled(const std::string& filterName, bool enabled);

    /**
     * @brief 设置滤镜参数
     *
     * @param filterName 滤镜名称
     * @param paramName 参数名称
     * @param value 参数值
     * @return 是否成功
     */
    virtual bool SetFilterParam(const std::string& filterName, const std::string& paramName, double value);

protected:
    CameraFrameBridge();
    virtual ~CameraFrameBridge();

private:
    /** 宽度 */
    int width_;

    /** 高度 */
    int height_;

    /** 帧率 */
    int fps_;

    /** 是否已初始化 */
    bool initialized_;

    /** 是否运行中 */
    bool running_;

    /** 渲染器数据 */
    RendererData* renderer_;

    /** 处理器数据 */
    ProcessorData* processor_;

    /** 互斥锁 */
    void* mutex_;
};

} // namespace sdk
} // namespace camera_stream

#endif // CAMERA_STREAM_CAMERA_FRAME_BRIDGE_H
