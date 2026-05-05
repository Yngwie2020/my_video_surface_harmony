/**
 * ============================================================================
 * native_camera.cc - C++层相机实现
 * ============================================================================
 *
 * 【实现说明】
 * 使用HarmonyOS OH_Camera API实现纯C++层相机
 *
 * ============================================================================
 */

#include "native_camera.h"
#include "renderer/native_window_renderer.h"
#include "core/video_converter.h"
#include "processor/filter_chain.h"
#include "processor/filters/grayscale_filter.h"
#include <mutex>
#include <atomic>

// ============================================================================
// 日志宏
// ============================================================================
#define LOG_TAG "NativeCamera"
#define LOGI(fmt, ...) printf("[I][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)
#define LOGE(fmt, ...) printf("[E][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)

// ============================================================================
// OH_Camera API 前向声明
// ============================================================================
/**
 * 【HarmonyOS Native Camera API】
 * 实际使用时需要包含 <camera/native_camera.h>
 * 这里使用前向声明和函数指针模拟
 */

// OH_Camera句柄类型
typedef void* OH_Camera;

// OH_Camera函数指针类型
extern "C" {
    // 创建相机
    typedef OH_Camera* (*FN_OH_Camera_Create)(int cameraId);

    // 打开相机
    typedef int (*FN_OH_Camera_Open)(OH_Camera* camera);

    // 启动预览
    typedef int (*FN_OH_Camera_StartPreview)(OH_Camera* camera, void* surface);

    // 停止预览
    typedef int (*FN_OH_Camera_StopPreview)(OH_Camera* camera);

    // 关闭相机
    typedef int (*FN_OH_Camera_Close)(OH_Camera* camera);

    // 设置帧回调
    typedef int (*FN_OH_Camera_SetFrameCallback)(
        OH_Camera* camera,
        void (*callback)(void* camera, const uint8_t* data, int width, int height, int64_t timestamp),
        void* userData
    );
}

namespace camera_stream {
namespace sdk {

// ============================================================================
// C++层相机实现
// ============================================================================

class NativeCameraImpl : public INativeCamera {
public:
    NativeCameraImpl()
        : camera_(nullptr)
        , config_(NativeCameraConfig::Default())
        , previewing_(false)
        , initialized_(false)
        , frame_count_(0) {
        LOGI("NativeCameraImpl created");
    }

    ~NativeCameraImpl() override {
        Close();
    }

    bool Open(const NativeCameraConfig& config) override {
        LOGI("Open camera: %dx%d@%dfps", config.width, config.height, config.fps);

        std::lock_guard<std::mutex> lock(mutex_);

        config_ = config;

        // TODO: 实际实现中，这里需要调用 OH_Camera_Create 和 OH_Camera_Open
        // 示例：
        // camera_ = OH_Camera_Create(config.cameraPosition);
        // if (OH_Camera_Open(camera_) != 0) {
        //     LOGE("Failed to open camera");
        //     return false;
        // }

        // 初始化渲染器
        renderer_ = renderer::NativeWindowRenderer::Create();
        if (!renderer_) {
            LOGE("Failed to create renderer");
            return false;
        }

        // 初始化视频处理器
        auto convertConfig = core::ConvertConfig::Default();
        converter_ = core::VideoConverter::Create(convertConfig);

        filter_chain_ = processor::FilterChain::Create();
        grayscale_filter_ = processor::GrayscaleFilter::Create();
        filter_chain_->AddFilter(grayscale_filter_);

        initialized_ = true;
        LOGI("Camera opened successfully (simulated)");
        return true;
    }

    bool StartPreview(const std::string& surfaceId) override {
        LOGI("StartPreview: surfaceId=%s", surfaceId.c_str());

        std::lock_guard<std::mutex> lock(mutex_);

        if (!initialized_) {
            LOGE("Camera not initialized");
            return false;
        }

        // 设置渲染器Surface
        renderer_->SetSurface(surfaceId, nullptr);
        renderer_->Initialize(config_.width, config_.height);
        renderer_->Start();

        // TODO: 实际实现中，这里需要调用 OH_Camera_StartPreview
        // 示例：
        // OH_NativeWindow* surface = GetNativeWindowFromSurfaceId(surfaceId);
        // if (OH_Camera_StartPreview(camera_, surface) != 0) {
        //     LOGE("Failed to start preview");
        //     return false;
        // }

        // 设置帧回调（模拟）
        // OH_Camera_SetFrameCallback(camera_, NativeCameraImpl::OnFrameCallback, this);

        previewing_ = true;
        frame_count_ = 0;

        LOGI("Preview started successfully (simulated)");

        // 启动模拟帧生成（用于演示）
        StartSimulatedFrames();

        return true;
    }

    void StopPreview() override {
        LOGI("StopPreview");

        std::lock_guard<std::mutex> lock(mutex_);

        if (!previewing_) {
            return;
        }

        // TODO: 实际实现中，这里需要调用 OH_Camera_StopPreview
        // OH_Camera_StopPreview(camera_);

        renderer_->Stop();
        previewing_ = false;

        LOGI("Preview stopped");
    }

    void Close() override {
        LOGI("Close camera");

        std::lock_guard<std::mutex> lock(mutex_);

        StopPreview();

        if (camera_) {
            // TODO: 实际实现中，这里需要调用 OH_Camera_Close
            // OH_Camera_Close(camera_);
            // OH_Camera_Destroy(camera_);
            camera_ = nullptr;
        }

        renderer_.reset();
        converter_.reset();
        filter_chain_.reset();
        grayscale_filter_.reset();

        initialized_ = false;
        LOGI("Camera closed");
    }

    void SetFrameCallback(FrameCallback callback) override {
        std::lock_guard<std::mutex> lock(mutex_);
        frame_callback_ = callback;
    }

    bool IsPreviewing() const override {
        return previewing_.load();
    }

private:
    /**
     * @brief 帧回调（静态函数）
     */
    static void OnFrameCallback(void* camera, const uint8_t* data,
                                int width, int height, int64_t timestamp) {
        NativeCameraImpl* impl = static_cast<NativeCameraImpl*>(camera);
        if (impl) {
            impl->HandleFrame(data, width, height, timestamp);
        }
    }

    /**
     * @brief 处理帧数据
     */
    void HandleFrame(const uint8_t* yuvData, int width, int height, int64_t timestamp) {
        // 步骤1: YUV → RGBA 转换
        const size_t outputSize = width * height * 4;
        std::unique_ptr<uint8_t[]> outputBuffer(new uint8_t[outputSize]);

        core::FrameData inputFrame;
        inputFrame.data = yuvData;
        inputFrame.width = width;
        inputFrame.height = height;
        inputFrame.stride = width;
        inputFrame.timestamp = timestamp;
        inputFrame.frameNumber = frame_count_;

        auto result = converter_->Process(inputFrame, outputBuffer.get());
        if (result != core::ProcessResult::kSuccess) {
            LOGE("VideoConverter failed");
            return;
        }

        // 步骤2: 应用滤镜
        core::FrameData rgbaFrame;
        rgbaFrame.data = outputBuffer.get();
        rgbaFrame.width = width;
        rgbaFrame.height = height;
        rgbaFrame.stride = width * 4;
        rgbaFrame.timestamp = timestamp;
        rgbaFrame.frameNumber = frame_count_;

        filter_chain_->Process(rgbaFrame, outputBuffer.get());

        // 步骤3: 渲染到Native Window
        renderer_->RenderFrame(outputBuffer.get(), width, height);

        // 步骤4: 回调给用户（如果设置了）
        if (frame_callback_) {
            frame_callback_(outputBuffer.get(), width, height, timestamp);
        }

        frame_count_++;

        // 每30帧输出一次日志
        if (frame_count_ % 30 == 0) {
            LOGI("Processed %d frames (C++ layer)", frame_count_);
        }
    }

    /**
     * @brief 启动模拟帧生成（用于演示）
     */
    void StartSimulatedFrames() {
        // 在实际实现中，这不需要
        // 真实的相机数据会通过OH_Camera自动回调
    }

    /** OH_Camera句柄 */
    OH_Camera* camera_;

    /** 相机配置 */
    NativeCameraConfig config_;

    /** 渲染器 */
    renderer::NativeWindowRendererPtr renderer_;

    /** 视频转换器 */
    std::shared_ptr<core::VideoConverter> converter_;

    /** 滤镜链 */
    std::shared_ptr<processor::FilterChain> filter_chain_;

    /** 黑白滤镜 */
    std::shared_ptr<processor::GrayscaleFilter> grayscale_filter_;

    /** 是否预览中 */
    std::atomic<bool> previewing_;

    /** 是否已初始化 */
    bool initialized_;

    /** 帧计数 */
    int frame_count_;

    /** 用户帧回调 */
    FrameCallback frame_callback_;

    /** 互斥锁 */
    std::mutex mutex_;
};

// ============================================================================
// 相机工厂实现
// ============================================================================

NativeCameraPtr CreateNativeCamera() {
    return std::make_shared<NativeCameraImpl>();
}

} // namespace sdk
} // namespace camera_stream
