/**
 * ============================================================================
 * camera_frame_bridge.cc - ArkTS与C++层相机帧数据桥接实现
 * ============================================================================
 *
 * 【实现说明】
 * 实现从ArkTS层接收相机帧数据到C++层的桥接功能
 *
 * ============================================================================
 */

#include "camera_frame_bridge.h"
#include "frame_processor.h"
#include "renderer/oh_native_window_wrapper.h"
#include "log.h"
#include "core/video_config.h"
#include <mutex>
#include <cstring>
#include <memory>

namespace camera_stream {
namespace sdk {

// ============================================================================
// CameraFrameBridge实现
// ============================================================================

CameraFrameBridge::CameraFrameBridge()
    : width_(0)
    , height_(0)
    , fps_(30)
    , initialized_(false)
    , running_(false)
    , renderer_(nullptr)
    , processor_(nullptr)
    , mutex_(new std::mutex()) {
    LOGI("CameraFrameBridge created");
}

CameraFrameBridge::~CameraFrameBridge() {
    Release();
    delete static_cast<std::mutex*>(mutex_);
}

CameraFrameBridge& CameraFrameBridge::GetInstance() {
    static CameraFrameBridge instance;
    return instance;
}

bool CameraFrameBridge::Initialize(int width, int height, int fps) {
    LOGI("Initialize: %dx%d@%dfps", width, height, fps);

    std::lock_guard<std::mutex> lock(*static_cast<std::mutex*>(mutex_));

    width_ = width;
    height_ = height;
    fps_ = fps;

    if (processor_) {
        delete processor_;
        processor_ = nullptr;
    }

    // 使用已有的FrameProcessorPipeline
    processor_ = new ProcessorData();
    processor_->frameProcessor = &FrameProcessorPipeline::GetInstance();

    initialized_ = true;
    LOGI("CameraFrameBridge initialized successfully");
    return true;
}

bool CameraFrameBridge::SetSurface(const std::string& surfaceId, void* env) {
    LOGI("SetSurface: surfaceId=%s", surfaceId.c_str());

    std::lock_guard<std::mutex> lock(*static_cast<std::mutex*>(mutex_));

    // 创建OH_NativeWindow包装器
    auto windowWrapper = renderer::OHNativeWindowWrapper::Create(surfaceId, env);
    if (!windowWrapper) {
        LOGE("Failed to create OHNativeWindowWrapper");
        return false;
    }

    // 配置窗口
    if (!windowWrapper->Configure(width_, height_, 5)) { // 5 = RGBA_8888
        LOGE("Failed to configure OHNativeWindowWrapper");
        return false;
    }

    if (renderer_) {
        renderer_->nativeWindowWrapper->Release();
        renderer_->nativeWindowWrapper.reset();
        delete renderer_;
        renderer_ = nullptr;
    }

    // 创建渲染器包装器
    renderer_ = new RendererData();
    renderer_->nativeWindowWrapper = windowWrapper;

    initialized_ = true;
    LOGI("Surface set successfully");
    return true;
}

bool CameraFrameBridge::ProcessFrame(const uint8_t* data, int width, int height, int64_t timestamp) {
    LOGI_TAG("FrameBridge", "ProcessFrame called: data=%p, size=%dx%d, ts=%ld, initialized=%d, running=%d",
             data, width, height, timestamp, initialized_, running_);

    if (!initialized_ || !running_) {
        LOGW_TAG("FrameBridge", "ProcessFrame: not ready (initialized=%d, running=%d)", initialized_, running_);
        return false;
    }

    // 参数检查
    if (!data) {
        LOGE_TAG("FrameBridge", "Invalid frame data");
        return false;
    }

    // 【防御性边界 / LoD + SRP】
    // CameraFrameBridge 只负责“帧处理 + 渲染”的编排。
    // 如果上层没有成功设置 XComponent Surface，renderer_ 会为空。
    // 这里直接返回 false，而不是继续访问空指针导致 native 崩溃。
    if (!processor_ || !processor_->frameProcessor) {
        LOGE_TAG("FrameBridge", "Frame processor is not initialized");
        return false;
    }
    if (!renderer_ || !renderer_->nativeWindowWrapper) {
        LOGE_TAG("FrameBridge", "Render target is not initialized");
        return false;
    }

    // 如果帧大小发生变化，更新配置并重新配置渲染器
    if (width != width_ || height != height_) {
        LOGI_TAG("FrameBridge", "Frame size changed from %dx%d to %dx%d, updating configuration...",
                 width_, height_, width, height);

        width_ = width;
        height_ = height;

        // 重新配置渲染器
        if (renderer_ && renderer_->nativeWindowWrapper) {
            LOGI_TAG("FrameBridge", "Reconfiguring renderer for new size...");
            if (!renderer_->nativeWindowWrapper->Configure(width_, height_, 5)) {
                LOGE_TAG("FrameBridge", "Failed to reconfigure renderer");
            } else {
                LOGI_TAG("FrameBridge", "Renderer reconfigured successfully");
            }
        }
    }

    (void)timestamp; // 暂不使用

    // 使用FrameProcessorPipeline处理帧
    const size_t rgbaSize = width * height * 4;
    std::unique_ptr<uint8_t[]> rgbaBuffer(new uint8_t[rgbaSize]);

    LOGI_TAG("FrameBridge", "Starting frame processing...");
    bool success = processor_->frameProcessor->ProcessFrame(
        data, width, height, rgbaBuffer.get()
    );

    if (!success) {
        LOGE_TAG("FrameBridge", "FrameProcessorPipeline failed");
        return false;
    }

    LOGI_TAG("FrameBridge", "Frame processing successful, rendering...");

    // 渲染到Native Window
    if (!renderer_->nativeWindowWrapper->RenderFrame(rgbaBuffer.get(), width, height)) {
        LOGE_TAG("FrameBridge", "RenderFrame failed");
        return false;
    }

    LOGI_TAG("FrameBridge", "Frame rendered successfully");
    return true;
}

void CameraFrameBridge::Start() {
    std::lock_guard<std::mutex> lock(*static_cast<std::mutex*>(mutex_));
    running_ = true;
    LOGI("CameraFrameBridge started");
}

void CameraFrameBridge::Stop() {
    std::lock_guard<std::mutex> lock(*static_cast<std::mutex*>(mutex_));
    running_ = false;
    LOGI("CameraFrameBridge stopped");
}

void CameraFrameBridge::Release() {
    LOGI("Release resources");

    std::lock_guard<std::mutex> lock(*static_cast<std::mutex*>(mutex_));

    // 【关键修复】
    // 不能在持有 mutex_ 时再调用 Stop()，因为 Stop() 内部也会锁同一把
    // std::mutex。std::mutex 不是可重入锁，重复加锁会死锁。
    running_ = false;

    if (renderer_) {
        renderer_->nativeWindowWrapper->Release();
        renderer_->nativeWindowWrapper.reset();
        delete renderer_;
        renderer_ = nullptr;
    }

    if (processor_) {
        processor_->frameProcessor = nullptr;
        delete processor_;
        processor_ = nullptr;
    }

    initialized_ = false;
    LOGI("CameraFrameBridge released");
}

bool CameraFrameBridge::IsInitialized() const {
    return initialized_;
}

bool CameraFrameBridge::IsRunning() const {
    return running_;
}

bool CameraFrameBridge::SetFilterEnabled(const std::string& filterName, bool enabled) {
    std::lock_guard<std::mutex> lock(*static_cast<std::mutex*>(mutex_));

    if (!processor_ || !processor_->frameProcessor) {
        return false;
    }

    return processor_->frameProcessor->SetFilterEnabled(filterName, enabled);
}

bool CameraFrameBridge::SetFilterParam(const std::string& filterName, const std::string& paramName, double value) {
    std::lock_guard<std::mutex> lock(*static_cast<std::mutex*>(mutex_));

    if (!processor_ || !processor_->frameProcessor) {
        return false;
    }

    return processor_->frameProcessor->SetFilterParam(filterName, paramName, value);
}

} // namespace sdk
} // namespace camera_stream
