/**
 * ============================================================================
 * native_camera.h - C++层相机实现
 * ============================================================================
 *
 * 【文件说明】
 * 使用HarmonyOS OH_Camera API实现纯C++层相机
 *
 * 【数据流】
 * OH_Camera → YUV回调 → VideoConverter → FilterChain → OH_NativeWindow渲染
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_NATIVE_CAMERA_H
#define CAMERA_STREAM_NATIVE_CAMERA_H

#include <memory>
#include <string>
#include <functional>
#include <stdint.h>

namespace camera_stream {
namespace sdk {

// ============================================================================
// 帧数据回调
// ============================================================================
/**
 * @brief 帧数据回调函数类型
 *
 * @param data YUV数据（YUV420SP格式）
 * @param width 宽度
 * @param height 高度
 * @param timestamp 时间戳
 * @param userData 用户数据
 */
using FrameCallback = std::function<void(const uint8_t* data, int width, int height, int64_t timestamp)>;

// ============================================================================
// 相机配置
// ============================================================================
/**
 * @brief 相机配置
 */
struct NativeCameraConfig {
    /** 宽度 */
    int width;

    /** 高度 */
    int height;

    /** 帧率 */
    int fps;

    /** 相机位置（0=后置，1=前置） */
    int cameraPosition;

    /**
     * @brief 默认配置（640x480@30fps）
     */
    static NativeCameraConfig Default() {
        return NativeCameraConfig{
            640,
            480,
            30,
            0  // 后置相机
        };
    }
};

// ============================================================================
// C++层相机接口
// ============================================================================
/**
 * @brief C++层相机接口
 *
 * 【功能】
 * - 使用OH_Camera API创建和管理相机
 * - 在C++层接收YUV帧数据
 * - 通过回调函数传递帧数据
 * - 完全在C++层处理相机逻辑
 */
class INativeCamera {
public:
    virtual ~INativeCamera() = default;

    /**
     * @brief 打开相机
     *
     * @param config 相机配置
     * @return 是否成功
     */
    virtual bool Open(const NativeCameraConfig& config) = 0;

    /**
     * @brief 启动预览
     *
     * @param surfaceId XComponent的surfaceId
     * @return 是否成功
     */
    virtual bool StartPreview(const std::string& surfaceId) = 0;

    /**
     * @brief 停止预览
     */
    virtual void StopPreview() = 0;

    /**
     * @brief 关闭相机
     */
    virtual void Close() = 0;

    /**
     * @brief 设置帧回调
     *
     * @param callback 帧回调函数
     */
    virtual void SetFrameCallback(FrameCallback callback) = 0;

    /**
     * @brief 获取当前状态
     *
     * @return true=预览中，false=已停止
     */
    virtual bool IsPreviewing() const = 0;
};

/**
 * @brief C++层相机智能指针类型
 */
using NativeCameraPtr = std::shared_ptr<INativeCamera>;

// ============================================================================
// 相机工厂
// ============================================================================
/**
 * @brief 创建C++层相机
 *
 * @return 相机实例
 */
NativeCameraPtr CreateNativeCamera();

} // namespace sdk
} // namespace camera_stream

#endif // CAMERA_STREAM_NATIVE_CAMERA_H
