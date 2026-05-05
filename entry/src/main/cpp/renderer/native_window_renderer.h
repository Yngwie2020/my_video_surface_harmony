/**
 * ============================================================================
 * native_window_renderer.h - C++层相机渲染器
 * ============================================================================
 *
 * 【文件说明】
 * 从C++层直接获取相机数据并渲染到Native Window
 *
 * 【数据流】
 * 相机(YUV) → C++处理(YUV→RGBA+滤镜) → OH_NativeWindow渲染
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_NATIVE_WINDOW_RENDERER_H
#define CAMERA_STREAM_NATIVE_WINDOW_RENDERER_H

#include <memory>
#include <string>
#include <atomic>
#include <mutex>
#include <cstdint>

// 前向声明 OH_NativeWindow
struct OH_NativeWindow;

namespace camera_stream {
namespace renderer {

/**
 * @brief Native Window渲染器
 *
 * 【功能】
 * - 直接在C++层获取相机数据
 * - 执行图像处理（格式转换、滤镜）
 * - 渲染到OH_NativeWindow
 */
class NativeWindowRenderer {
public:
    /**
     * @brief 创建渲染器
     */
    static std::shared_ptr<NativeWindowRenderer> Create();

    virtual ~NativeWindowRenderer() = default;

    /**
     * @brief 设置Native Window
     *
     * @param surfaceId XComponent的surfaceId
     * @param env NAPI环境
     * @return 是否成功
     */
    virtual bool SetSurface(const std::string& surfaceId, void* env) = 0;

    /**
     * @brief 初始化渲染器
     *
     * @param width 宽度
     * @param height 高度
     * @return 是否成功
     */
    virtual bool Initialize(int width, int height) = 0;

    /**
     * @brief 渲染一帧数据
     *
     * @param yuvData YUV数据（YUV420SP格式）
     * @param width 宽度
     * @param height 高度
     * @return 是否成功
     */
    virtual bool RenderFrame(const uint8_t* yuvData, int width, int height) = 0;

    /**
     * @brief 开始渲染
     */
    virtual void Start() = 0;

    /**
     * @brief 停止渲染
     */
    virtual void Stop() = 0;

    /**
     * @brief 释放资源
     */
    virtual void Release() = 0;
};

using NativeWindowRendererPtr = std::shared_ptr<NativeWindowRenderer>;

} // namespace renderer
} // namespace camera_stream

#endif // CAMERA_STREAM_NATIVE_WINDOW_RENDERER_H
