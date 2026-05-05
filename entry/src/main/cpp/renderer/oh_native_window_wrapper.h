/**
 * ============================================================================
 * oh_native_window_wrapper.h - OH_NativeWindow封装
 * ============================================================================
 *
 * 【文件说明】
 * 封装HarmonyOS的OH_NativeWindow API，用于在C++层直接渲染
 *
 * 【功能】
 * - 从XComponent的surfaceId获取Native Window
 * - 分配和释放图形缓冲区
 * - 渲染RGBA数据到Surface
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_OH_NATIVE_WINDOW_WRAPPER_H
#define CAMERA_STREAM_OH_NATIVE_WINDOW_WRAPPER_H

#include <memory>
#include <string>
#include <stdint.h>
#include <mutex>

// ============================================================================
// OH_NativeWindow API 前向声明
// ============================================================================
/**
 * 【HarmonyOS Native Window API】
 * 这些API来自libnative_window.so
 * 实际使用时需要包含 <native_window/external_window.h>
 */
#include <native_window/external_window.h>

// ============================================================================
// Native Window包装器
// ============================================================================

namespace camera_stream {
namespace renderer {

/**
 * @brief OH_NativeWindow包装器
 *
 * 【功能】
 * - 管理OH_NativeWindow的生命周期
 * - 提供缓冲区分配和渲染功能
 * - 处理stride（内存对齐）
 */
class OHNativeWindowWrapper {
public:
    /**
     * @brief 创建包装器
     *
     * @param surfaceId XComponent的surfaceId
     * @param env NAPI环境（用于获取XComponent）
     * @return 包装器智能指针，失败返回nullptr
     */
    static std::shared_ptr<OHNativeWindowWrapper> Create(const std::string& surfaceId,
                                                       void* env);

    virtual ~OHNativeWindowWrapper();

    /**
     * @brief 配置窗口属性
     *
     * @param width 宽度
     * @param height 高度
     * @param format 像素格式（RGBA_8888）
     * @return 是否成功
     */
    virtual bool Configure(int width, int height, int format);

    /**
     * @brief 渲染一帧数据
     *
     * @param data RGBA数据
     * @param width 宽度
     * @param height 高度
     * @return 是否成功
     */
    virtual bool RenderFrame(const uint8_t* data, int width, int height);

    /**
     * @brief 释放资源
     */
    virtual void Release();

    /**
     * @brief 检查是否有效
     */
    virtual bool IsValid() const;

    /**
     * @brief 获取最后的错误信息
     */
    std::string GetLastError() const;

    /**
     * @brief 获取宽度
     */
    int GetWidth() const { return width_; }

    /**
     * @brief 获取高度
     */
    int GetHeight() const { return height_; }

protected:
    OHNativeWindowWrapper();

    /**
     * @brief 设置Native Window
     */
    bool SetNativeWindow(OHNativeWindow* window);

private:
    /**
     * @brief 分配缓冲区
     */
    bool AllocateBuffer();

    /**
     * @brief 拷贝数据到缓冲区，处理stride
     */
    void CopyDataWithStride(uint8_t* dst, const uint8_t* src,
                           int dstStride, int srcStride,
                           int width, int height);

    /** Native Window指针 */
    OHNativeWindow* native_window_;

    /** XComponent的surfaceId */
    std::string surface_id_;

    /** NAPI环境 */
    void* env_;

    /** 宽度和高度 */
    int width_;
    int height_;

    /** 像素格式 */
    int format_;

    /** 缓冲区stride（字节/行） */
    int stride_;

    /** 互斥锁 */
    std::mutex mutex_;

    /** 是否已配置 */
    bool configured_;

    /** 最后一次错误信息 */
    mutable std::string last_error_;
};

} // namespace renderer
} // namespace camera_stream

#endif // CAMERA_STREAM_OH_NATIVE_WINDOW_WRAPPER_H
