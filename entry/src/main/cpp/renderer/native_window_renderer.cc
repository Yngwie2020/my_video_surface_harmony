/**
 * ============================================================================
 * native_window_renderer.cc - C++层相机渲染器实现
 * ============================================================================
 *
 * 【实现说明】
 * 使用OH_NativeWindow API直接在C++层渲染相机数据
 *
 * ============================================================================
 */

#include "native_window_renderer.h"
#include "core/video_converter.h"
#include "processor/filter_chain.h"
#include "processor/filters/grayscale_filter.h"
#include <mutex>
#include <cstring>

// ============================================================================
// 日志宏（简化版）
// ============================================================================
#define LOG_TAG "NativeWindowRenderer"
#define LOGI(fmt, ...) printf("[I][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)
#define LOGE(fmt, ...) printf("[E][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)

// ============================================================================
// OH_NativeWindow前向声明
// ============================================================================
// OH_NativeWindow是HarmonyOS的Native窗口类型
// 实际使用时需要包含 <native_window/external_window.h>
// 这里使用前向声明避免依赖
struct OH_NativeWindow;

namespace camera_stream {
namespace renderer {

// ============================================================================
// Native Window渲染器实现
// ============================================================================

class NativeWindowRendererImpl : public NativeWindowRenderer {
public:
    NativeWindowRendererImpl()
        : native_window_(nullptr)
        , width_(0)
        , height_(0)
        , running_(false)
        , initialized_(false)
        , frame_count_(0) {
        LOGI("NativeWindowRendererImpl created");
    }

    ~NativeWindowRendererImpl() override {
        Release();
    }

    bool SetSurface(const std::string& surfaceId, void* env) override {
        LOGI("SetSurface: surfaceId=%s", surfaceId.c_str());

        std::lock_guard<std::mutex> lock(mutex_);

        // TODO: 实际实现中，需要从XComponent获取Native Window
        // 这里使用模拟实现
        surface_id_ = surfaceId;
        env_ = env;

        LOGI("Surface set successfully (simulated)");
        return true;
    }

    bool Initialize(int width, int height) override {
        LOGI("Initialize: %dx%d", width, height);

        std::lock_guard<std::mutex> lock(mutex_);

        width_ = width;
        height_ = height;

        // 初始化视频转换器
        auto convertConfig = core::ConvertConfig::Default();
        converter_ = core::VideoConverter::Create(convertConfig);

        if (!converter_) {
            LOGE("Failed to create VideoConverter");
            return false;
        }

        // 初始化滤镜链
        filter_chain_ = processor::FilterChain::Create();
        grayscale_filter_ = processor::GrayscaleFilter::Create();
        filter_chain_->AddFilter(grayscale_filter_);

        initialized_ = true;
        LOGI("Renderer initialized successfully");
        return true;
    }

    bool RenderFrame(const uint8_t* yuvData, int width, int height) override {
        if (!initialized_ || !running_) {
            return false;
        }

        std::lock_guard<std::mutex> lock(mutex_);

        // 准备输入帧数据
        core::FrameData inputFrame;
        inputFrame.data = yuvData;
        inputFrame.width = width;
        inputFrame.height = height;
        inputFrame.stride = width;
        inputFrame.timestamp = 0;
        inputFrame.frameNumber = 0;

        // 分配输出缓冲区（RGBA）
        const size_t outputSize = width * height * 4;
        output_buffer_.reset(new uint8_t[outputSize]);

        // 步骤1: YUV → RGBA 转换
        auto convertResult = converter_->Process(inputFrame, output_buffer_.get());
        if (convertResult != core::ProcessResult::kSuccess) {
            LOGE("VideoConverter failed");
            return false;
        }

        // 步骤2: 应用滤镜链
        core::FrameData rgbaFrame;
        rgbaFrame.data = output_buffer_.get();
        rgbaFrame.width = width;
        rgbaFrame.height = height;
        rgbaFrame.stride = width * 4;
        rgbaFrame.timestamp = 0;
        rgbaFrame.frameNumber = 0;

        filter_chain_->Process(rgbaFrame, output_buffer_.get());

        // 步骤3: 渲染到Native Window
        return RenderToNativeWindow(output_buffer_.get(), width, height);
    }

    void Start() override {
        LOGI("Start rendering");
        running_ = true;
    }

    void Stop() override {
        LOGI("Stop rendering");
        running_ = false;
    }

    void Release() override {
        LOGI("Release resources");

        std::lock_guard<std::mutex> lock(mutex_);

        running_ = false;
        initialized_ = false;

        // 释放Native Window
        if (native_window_) {
            // TODO: 调用OH_NativeWindow_DestroyNativeWindow
            native_window_ = nullptr;
        }

        converter_.reset();
        filter_chain_.reset();
        grayscale_filter_.reset();
        output_buffer_.reset();

        LOGI("Resources released");
    }

private:
    /**
     * @brief 渲染到Native Window
     */
    bool RenderToNativeWindow(const uint8_t* rgbaData, int width, int height) {
        if (!native_window_) {
            // 模拟渲染（实际需要调用OH_NativeWindow API）
            frame_count_++;
            if (frame_count_ % 30 == 0) {
                LOGI("Simulated rendering: frame %d, %dx%d", frame_count_, width, height);
            }
            return true;
        }

        // TODO: 实际的Native Window渲染
        // 1. 获取Buffer (OH_NativeWindow_RequestBuffer)
        // 2. 拷贝数据
        // 3. 提交Buffer (OH_NativeWindow_FlushBuffer)

        (void)rgbaData; // 避免未使用参数警告
        return true;
    }

    /** Native Window */
    OH_NativeWindow* native_window_;

    /** Surface ID */
    std::string surface_id_;

    /** NAPI环境 */
    void* env_;

    /** 宽度和高度 */
    int width_;
    int height_;

    /** 是否运行中 */
    std::atomic<bool> running_;

    /** 是否已初始化 */
    bool initialized_;

    /** 视频转换器 */
    std::shared_ptr<core::VideoConverter> converter_;

    /** 滤镜链 */
    std::shared_ptr<processor::FilterChain> filter_chain_;

    /** 黑白滤镜 */
    std::shared_ptr<processor::GrayscaleFilter> grayscale_filter_;

    /** 输出缓冲区 */
    std::unique_ptr<uint8_t[]> output_buffer_;

    /** 帧计数（用于日志） */
    int frame_count_;

    /** 互斥锁 */
    std::mutex mutex_;
};

// ============================================================================
// 工厂方法实现
// ============================================================================

std::shared_ptr<NativeWindowRenderer> NativeWindowRenderer::Create() {
    return std::static_pointer_cast<NativeWindowRenderer>(
        std::make_shared<NativeWindowRendererImpl>()
    );
}

} // namespace renderer
} // namespace camera_stream
