/**
 * ============================================================================
 * consumer_surface_wrapper.cc - ConsumerSurface封装实现
 * ============================================================================
 */

#include "consumer_surface_wrapper.h"
#include "frame_processor.h"
#include "log.h"
#include <native_image/native_image.h>
#include <native_window/external_window.h>
#include <thread>
#include <chrono>
#include <cstring>
#include <memory>

// 前向声明HarmonyOS API函数
extern "C" {
    // native_image.h
    OH_NativeImage* OH_ConsumerSurface_Create(void);
    int32_t OH_ConsumerSurface_SetDefaultSize(OH_NativeImage* image, int32_t width, int32_t height);
    int32_t OH_ConsumerSurface_SetDefaultUsage(OH_NativeImage* image, uint64_t usage);
    int32_t OH_NativeImage_GetSurfaceId(OH_NativeImage* image, uint64_t* surfaceId);
    int32_t OH_NativeImage_AcquireNativeWindowBuffer(OH_NativeImage* image,
        OHNativeWindowBuffer** nativeWindowBuffer, int* fenceFd);
    int32_t OH_NativeImage_ReleaseNativeWindowBuffer(OH_NativeImage* image,
        OHNativeWindowBuffer* nativeWindowBuffer, int fenceFd);

    void OH_NativeImage_Destroy(OH_NativeImage** image);
}

namespace {
    // NATIVEBUFFER_USAGE 常量定义
    const uint64_t NATIVEBUFFER_USAGE_CPU_READ = (1ULL << 0);
    const uint64_t NATIVEBUFFER_USAGE_CPU_WRITE = (1ULL << 1);
}

namespace camera_stream {
namespace sdk {

// ============================================================================
// ConsumerSurfaceWrapper 实现
// ============================================================================

ConsumerSurfaceWrapper::ConsumerSurfaceWrapper(int width, int height)
    : width_(width)
    , height_(height)
    , surfaceId_(0)
    , consumerSurface_(nullptr)
    , acquiring_(false)
    , frameProcessor_(nullptr)
    , renderTarget_(nullptr) {
    LOGI("ConsumerSurfaceWrapper created: %dx%d", width, height);
}

ConsumerSurfaceWrapper::~ConsumerSurfaceWrapper() {
    Release();
}

std::shared_ptr<ConsumerSurfaceWrapper> ConsumerSurfaceWrapper::Create(int width, int height) {
    auto wrapper = std::shared_ptr<ConsumerSurfaceWrapper>(
        new ConsumerSurfaceWrapper(width, height));

    if (!wrapper->Initialize()) {
        LOGE("Failed to initialize ConsumerSurfaceWrapper");
        return nullptr;
    }

    return wrapper;
}

bool ConsumerSurfaceWrapper::Initialize() {
    std::lock_guard<std::mutex> lock(mutex_);

    LOGI("Initializing ConsumerSurface...");

    // 创建ConsumerSurface
    consumerSurface_ = OH_ConsumerSurface_Create();
    if (!consumerSurface_) {
        LOGE("OH_ConsumerSurface_Create failed");
        return false;
    }

    // 设置默认大小
    int32_t ret = OH_ConsumerSurface_SetDefaultSize(consumerSurface_, width_, height_);
    if (ret != 0) {
        LOGE("OH_ConsumerSurface_SetDefaultSize failed: %d", ret);
        return false;
    }

    // 设置usage - CPU读写
    ret = OH_ConsumerSurface_SetDefaultUsage(consumerSurface_,
        NATIVEBUFFER_USAGE_CPU_READ | NATIVEBUFFER_USAGE_CPU_WRITE);
    if (ret != 0) {
        LOGE("OH_ConsumerSurface_SetDefaultUsage failed: %d", ret);
        return false;
    }

    // 获取surfaceId
    ret = OH_NativeImage_GetSurfaceId(consumerSurface_, &surfaceId_);
    if (ret != 0) {
        LOGE("OH_NativeImage_GetSurfaceId failed: %d", ret);
        return false;
    }

    // 转换为字符串
    surfaceIdString_ = std::to_string(surfaceId_);

    LOGI("ConsumerSurface initialized successfully, surfaceId=%lu", (unsigned long)surfaceId_);
    return true;
}

void ConsumerSurfaceWrapper::StartAcquisition() {
    LOGI("Starting frame acquisition...");

    if (acquiring_) {
        LOGI("Already acquiring");
        return;
    }

    if (!consumerSurface_) {
        LOGE("ConsumerSurface is null, cannot start acquisition");
        return;
    }

    acquiring_ = true;
    acquisitionThread_ = std::make_unique<std::thread>(
        &ConsumerSurfaceWrapper::AcquisitionLoop, this);

    LOGI("Frame acquisition started");
}

void ConsumerSurfaceWrapper::StopAcquisition() {
    LOGI("Stopping frame acquisition...");

    acquiring_ = false;

    if (acquisitionThread_ && acquisitionThread_->joinable()) {
        acquisitionThread_->join();
        acquisitionThread_.reset();
    }

    LOGI("Frame acquisition stopped");
}

void ConsumerSurfaceWrapper::AcquisitionLoop() {
    LOGI("Acquisition loop started");

    int loopCount = 0;
    int bufferCount = 0;
    int noBufferCount = 0;

    while (acquiring_) {
        if (!consumerSurface_) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        // 获取最新buffer
        OHNativeWindowBuffer* buffer = nullptr;
        int fenceFd = -1;
        int32_t ret = OH_NativeImage_AcquireNativeWindowBuffer(
            consumerSurface_, &buffer, &fenceFd);

        loopCount++;

        if (ret != 0 || !buffer) {
            // 没有可用buffer，短暂等待
            noBufferCount++;
            if (noBufferCount % 100 == 0) {
                LOGI("Acquisition loop: no buffer available (loop=%d, noBuffer=%d)",
                     loopCount, noBufferCount);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        bufferCount++;
        if (bufferCount % 30 == 0) {
            LOGI("Acquisition loop: acquired %d buffers (total loops: %d)",
                 bufferCount, loopCount);
        }

        // 处理buffer
        ProcessAcquiredBuffer(buffer);

        // 释放buffer回队列
        OH_NativeImage_ReleaseNativeWindowBuffer(consumerSurface_, buffer, fenceFd);
    }

    LOGI("Acquisition loop stopped (total buffers: %d, loops: %d)", bufferCount, loopCount);
}

void ConsumerSurfaceWrapper::ProcessAcquiredBuffer(OHNativeWindowBuffer* buffer) {
    if (!buffer) {
        return;
    }

    // 获取BufferHandle
    BufferHandle* bufferHandle = OH_NativeWindow_GetBufferHandleFromNative(buffer);
    if (!bufferHandle) {
        LOGE("Failed to get BufferHandle");
        return;
    }

    // 获取数据指针
    //
    // 【关键修复 / SRP】
    // 这里必须使用 HarmonyOS SDK 在 <native_window/external_window.h>
    // 里定义的真实 BufferHandle 结构，不能自己手写一个“看起来差不多”
    // 的结构再 reinterpret_cast。
    //
    // 原因给新人解释一下：
    // - C/C++ 结构体字段在内存里是按声明顺序摆放的。
    // - 如果我们自己定义的字段顺序和系统真实结构不一致，那么
    //   bufferHandle->virAddr 读到的就不是图像内存地址，而可能是 fd、
    //   width、stride 等其他字段拼出来的假地址。
    // - 后面 YUV 转 RGBA 会按这个假地址读内存，最常见结果就是
    //   signal 11 / SIGSEGV，也就是你日志里的闪退。
    void* virAddr = bufferHandle->virAddr;
    if (!virAddr) {
        LOGE("Buffer virAddr is null");
        return;
    }

    // 准备帧数据
    FrameData frame;
    frame.data = static_cast<const uint8_t*>(virAddr);
    frame.width = bufferHandle->width;
    frame.height = bufferHandle->height;
    frame.stride = bufferHandle->stride;
    frame.format = bufferHandle->format;
    frame.timestamp = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();

    // 计算数据大小
    // 根据格式计算
    if (frame.format == 5) { // RGBA_8888
        frame.dataSize = frame.width * frame.height * 4;
    } else if (frame.format == 1) { // YCRCB_SP420 (NV21/YUV420SP)
        frame.dataSize = frame.width * frame.height * 3 / 2;
    } else {
        frame.dataSize = frame.stride * frame.height;
    }

    // 调用帧回调（如果设置）
    if (frameCallback_) {
        frameCallback_(frame);
    }

    // TODO: 使用帧处理器处理并渲染
    // 目前先只提供回调，避免类型依赖问题
    // if (frameProcessor_ && renderTarget_) {
    //     const size_t rgbaSize = frame.width * frame.height * 4;
    //     std::unique_ptr<uint8_t[]> rgbaBuffer(new uint8_t[rgbaSize]);
    //     bool success = frameProcessor_->ProcessFrame(
    //         frame.data, frame.width, frame.height, rgbaBuffer.get());
    //     if (success) {
    //         renderTarget_->RenderFrame(rgbaBuffer.get(), frame.width, frame.height);
    //     }
    // }
}

void ConsumerSurfaceWrapper::Release() {
    LOGI("Releasing ConsumerSurface...");

    StopAcquisition();

    std::lock_guard<std::mutex> lock(mutex_);

    if (consumerSurface_) {
        // 【资源管理 / SRP】
        // ConsumerSurfaceWrapper 创建了 OH_NativeImage，因此也必须负责销毁。
        // 只把指针置空不会释放系统侧 BufferQueue，停止/重启预览后容易出现
        // "all buffer are using"。
        OH_NativeImage_Destroy(&consumerSurface_);
    }

    LOGI("ConsumerSurface released");
}

} // namespace sdk
} // namespace camera_stream
