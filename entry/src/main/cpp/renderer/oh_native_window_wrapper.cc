/**
 * ============================================================================
 * oh_native_window_wrapper.cc - OH_NativeWindow封装实现
 * ============================================================================
 *
 * 【实现说明】
 * 实现OH_NativeWindow的封装，提供缓冲区分配和渲染功能
 *
 * ============================================================================
 */

#include "oh_native_window_wrapper.h"
#include <cstring>
#include <native_window/external_window.h>

// ============================================================================
// 日志宏
// ============================================================================
#define LOG_TAG "OHNativeWindowWrapper"
#define LOGI(fmt, ...) printf("[I][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)
#define LOGE(fmt, ...) printf("[E][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)

namespace camera_stream {
namespace renderer {

// 格式常量 - 使用HarmonyOS的格式定义
constexpr int PIXEL_FORMAT_RGBA_8888 = 5;  // PIXEL_FORMAT_RGBA_8888
constexpr int PIXEL_FORMAT_YCRCB_420_SP = 1; // YUV420SP格式

// ============================================================================
// OHNativeWindowWrapper实现
// ============================================================================

OHNativeWindowWrapper::OHNativeWindowWrapper()
    : native_window_(nullptr)
    , env_(nullptr)
    , width_(0)
    , height_(0)
    , format_(PIXEL_FORMAT_RGBA_8888)
    , stride_(0)
    , configured_(false) {
    LOGI("OHNativeWindowWrapper created");
}

OHNativeWindowWrapper::~OHNativeWindowWrapper() {
    Release();
}

bool OHNativeWindowWrapper::Configure(int width, int height, int format) {
    LOGI("Configure: %dx%d, format=%d", width, height, format);

    std::lock_guard<std::mutex> lock(mutex_);

    if (!native_window_) {
        last_error_ = "Native window not set";
        LOGE("Configure failed: %s", last_error_.c_str());
        return false;
    }

    width_ = width;
    height_ = height;
    format_ = format;

    // 使用真实的OH_NativeWindow API设置缓冲区大小和格式
    int ret = OH_NativeWindow_NativeWindowHandleOpt(
        native_window_,
        SET_BUFFER_GEOMETRY,
        width, height
    );

    if (ret != 0) {
        last_error_ = "Failed to set buffer geometry";
        LOGE("OH_NativeWindow_NativeWindowHandleOpt(SET_BUFFER_GEOMETRY) failed: %d", ret);
        return false;
    }

    // 设置缓冲区格式
    ret = OH_NativeWindow_NativeWindowHandleOpt(
        native_window_,
        SET_FORMAT,
        format
    );

    if (ret != 0) {
        last_error_ = "Failed to set buffer format";
        LOGE("OH_NativeWindow_NativeWindowHandleOpt(SET_FORMAT) failed: %d", ret);
        return false;
    }

    // 计算stride（RGBA格式，每像素4字节）
    stride_ = width * 4;

    configured_ = true;
    LOGI("Configured successfully, stride=%d", stride_);
    return true;
}

bool OHNativeWindowWrapper::RenderFrame(const uint8_t* data, int width, int height) {
    if (!configured_ || !native_window_) {
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);

    // 参数检查
    if (!data) {
        last_error_ = "Invalid data pointer";
        LOGE("RenderFrame failed: %s", last_error_.c_str());
        return false;
    }

    if (width != width_ || height != height_) {
        last_error_ = "Size mismatch";
        LOGE("RenderFrame failed: %s (expected %dx%d, got %dx%d)",
             last_error_.c_str(), width_, height_, width, height);
        return false;
    }

    // 使用真实的OH_NativeWindow渲染流程

    // 1. 请求缓冲区
    OHNativeWindowBuffer* buffer = nullptr;
    int fenceFd = -1;

    int ret = OH_NativeWindow_NativeWindowRequestBuffer(native_window_, &buffer, &fenceFd);
    if (ret != 0 || !buffer) {
        last_error_ = "Failed to request buffer";
        LOGE("OH_NativeWindow_NativeWindowRequestBuffer failed: %d", ret);
        return false;
    }

    // 2. 获取缓冲区句柄
    BufferHandle* bufferHandle = OH_NativeWindow_GetBufferHandleFromNative(buffer);
    if (!bufferHandle) {
        last_error_ = "Failed to get buffer handle";
        LOGE("OH_NativeWindow_GetBufferHandleFromNative failed");
        OH_NativeWindow_NativeObjectUnreference(buffer);
        return false;
    }

    // 3. 从BufferHandle获取虚拟地址和stride
    void* virAddr = bufferHandle->virAddr;
    if (!virAddr) {
        last_error_ = "Buffer virtual address is null";
        LOGE("BufferHandle->virAddr is null");
        OH_NativeWindow_NativeObjectUnreference(buffer);
        return false;
    }

    int32_t bufferStride = bufferHandle->stride;
    if (bufferStride <= 0) {
        last_error_ = "Invalid buffer stride";
        LOGE("BufferHandle->stride is invalid: %d", bufferStride);
        OH_NativeWindow_NativeObjectUnreference(buffer);
        return false;
    }

    // 4. 拷贝数据到缓冲区（处理stride）
    uint8_t* dst = static_cast<uint8_t*>(virAddr);
    CopyDataWithStride(dst, data, bufferStride, width * 4, width, height);

    // 5. 刷新缓冲区（渲染）
    Region region = {nullptr, 0}; // 整个缓冲区
    ret = OH_NativeWindow_NativeWindowFlushBuffer(native_window_, buffer, fenceFd, region);

    if (ret != 0) {
        last_error_ = "Failed to flush buffer";
        LOGE("OH_NativeWindow_NativeWindowFlushBuffer failed: %d", ret);
        // 取消缓冲区
        OH_NativeWindow_NativeWindowAbortBuffer(native_window_, buffer);
        return false;
    }

    // 6. 释放引用
    OH_NativeWindow_NativeObjectUnreference(buffer);

    return true;
}

void OHNativeWindowWrapper::Release() {
    LOGI("Release resources");

    std::lock_guard<std::mutex> lock(mutex_);

    if (native_window_) {
        OH_NativeWindow_DestroyNativeWindow(native_window_);
        native_window_ = nullptr;
    }

    configured_ = false;
    surface_id_.clear();
}

bool OHNativeWindowWrapper::IsValid() const {
    return native_window_ != nullptr && configured_;
}

std::string OHNativeWindowWrapper::GetLastError() const {
    return last_error_;
}

bool OHNativeWindowWrapper::SetNativeWindow(OHNativeWindow* window) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (native_window_) {
        last_error_ = "Native window already set";
        LOGE("SetNativeWindow failed: %s", last_error_.c_str());
        return false;
    }

    native_window_ = window;
    LOGI("Native window set successfully");
    return true;
}

bool OHNativeWindowWrapper::AllocateBuffer() {
    // OH_NativeWindow使用缓冲区队列，不需要手动分配
    // 这个方法保留用于兼容性
    return true;
}

void OHNativeWindowWrapper::CopyDataWithStride(uint8_t* dst, const uint8_t* src,
                                               int dstStride, int srcStride,
                                               int width, int height) {
    // 逐行拷贝，处理stride差异
    for (int y = 0; y < height; ++y) {
        const uint8_t* srcRow = src + y * srcStride;
        uint8_t* dstRow = dst + y * dstStride;
        std::memcpy(dstRow, srcRow, width * 4); // RGBA = 4 bytes/pixel
    }
}

// ============================================================================
// 工厂方法实现
// ============================================================================

std::shared_ptr<OHNativeWindowWrapper> OHNativeWindowWrapper::Create(
    const std::string& surfaceId,
    void* env) {

    LOGI("Creating OHNativeWindowWrapper for surface: %s", surfaceId.c_str());

    // 将surfaceId字符串转换为uint64_t
    uint64_t surfaceIdValue = 0;
    try {
        surfaceIdValue = std::stoull(surfaceId);
    } catch (...) {
        LOGE("Invalid surfaceId format: %s", surfaceId.c_str());
        return nullptr;
    }

    // 从surfaceId创建Native Window
    OHNativeWindow* window = nullptr;
    int ret = OH_NativeWindow_CreateNativeWindowFromSurfaceId(surfaceIdValue, &window);

    if (ret != 0 || !window) {
        LOGE("OH_NativeWindow_CreateNativeWindowFromSurfaceId failed: %d, surfaceId=%s",
             ret, surfaceId.c_str());
        return nullptr;
    }

    auto wrapper = std::shared_ptr<OHNativeWindowWrapper>(
        new OHNativeWindowWrapper()
    );

    // 设置Native Window
    if (!wrapper->SetNativeWindow(window)) {
        OH_NativeWindow_DestroyNativeWindow(window);
        return nullptr;
    }

    // 保存surfaceId和env
    wrapper->surface_id_ = surfaceId;
    wrapper->env_ = env;

    LOGI("OHNativeWindowWrapper created successfully");
    return wrapper;
}

} // namespace renderer
} // namespace camera_stream
