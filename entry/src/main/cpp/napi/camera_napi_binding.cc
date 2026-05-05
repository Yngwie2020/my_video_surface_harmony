/**
 * ============================================================================
 * camera_napi_binding.cpp - NAPI接口绑定层
 * ============================================================================
 *
 * 【文件说明】
 * 本文件是ArkTS与C++之间的桥梁
 * 它将ArkTS的方法调用转换为C++的方法调用
 *
 * 【设计原则应用】
 * 1. 【接口隔离原则 ISP】
 *    - 只导出必要的接口给ArkTS
 *    - 隐藏C++内部实现细节
 *
 * 2. 【依赖倒置原则 DIP】
 *    - NAPI层依赖CameraRenderer接口
 *    - 不依赖CameraRenderer的具体实现
 *
 * 3. 【单一职责原则 SRP】
 *    - 只负责类型转换和方法转发
 *    - 不包含业务逻辑
 *
 * 4. 【迪米特法则 LoD】
 *    - NAPI层只与CameraRenderer通信
 *    - 不直接访问Surface、Config等内部对象
 *
 * 【Android类比】
 * 类似于Android的JNI绑定层：
 * ```java
 * // Java侧
 * public native boolean setSurface(String surfaceId);
 *
 * // JNI侧 (C++)
 * JNIEXPORT jboolean JNICALL
 * Java_com_example_Camera_setSurface(JNIEnv* env, jobject thiz, jstring surfaceId) {
 *     // 转换参数并调用C++方法
 * }
 * ```
 *
 * 【新人学习笔记】
 * - "NAPI"：Native API，鸿蒙的JNI等价物
 * - "绑定"：将ArkTS方法和C++方法连接起来
 * - "类型转换"：在ArkTS类型和C++类型之间转换
 *
 * ============================================================================
 */

#include "sdk/camera_renderer.h"
#include "sdk/frame_processor.h"
#include "sdk/native_camera.h"
#include "sdk/camera_frame_bridge.h"
#include "sdk/consumer_surface_wrapper.h"
#include "sdk/log.h"
#include "core/video_config.h"
#include "core/video_converter.h"
#include "processor/filter_chain.h"
#include "processor/filters/grayscale_filter.h"
#include <napi/native_api.h>
#include <cstring>
#include <memory>
#include <string>

// ============================================================================
// 命名空间
// ============================================================================
using namespace camera_stream;
using namespace camera_stream::core;

// ============================================================================
// NAPI辅助工具类
// ============================================================================
/**
 * @brief NAPI辅助工具
 *
 * 【设计原则：单一职责 SRP】
 * - 封装NAPI类型转换逻辑
 * - 提供类型安全的转换方法
 *
 * 【新人学习笔记】
 * - "工具类"：包含静态方法的类
 * - - "静态方法"：不需要创建对象就可以调用
 * - 例如：NapiHelper::GetString(env, value)
 */
namespace NapiHelper {

// ----------------------------------------------------------------------------
// 字符串转换
// ----------------------------------------------------------------------------

/**
 * @brief 从napi_value获取字符串
 *
 * 【新人学习笔记】
 * - "napi_value"：ArkTS值在C++中的表示
 * - - 类似于Android JNI的jstring
 * - - 需要调用NAPI API进行转换
 *
 * @param env NAPI环境
 * @param value ArkTS字符串值
 * @return C++字符串
 */
inline std::string GetString(napi_env env, napi_value value) {
    if (value == nullptr) {
        return "";
    }

    // 第一次调用：获取字符串长度
    /**
     * 【新人学习笔记】
     * - NAPI API通常需要两次调用
     * - 第一次获取长度，第二次获取数据
     * - 这是C语言API的常见模式
     */
    size_t length = 0;
    napi_status status = napi_get_value_string_utf8(env, value, nullptr, 0, &length);
    if (status != napi_ok || length == 0) {
        return "";
    }

    // 第二次调用：获取字符串内容
    /**
     * 【新人学习笔记】
     * - "std::string"：C++字符串类
     * - 自动管理内存，比C风格的char*更安全
     */
    std::string result(length, '\0');
    status = napi_get_value_string_utf8(env, value, &result[0], length + 1, &length);
    if (status != napi_ok) {
        return "";
    }

    return result;
}

// ----------------------------------------------------------------------------
// 整数转换
// ----------------------------------------------------------------------------

/**
 * @brief 从napi_value获取整数
 *
 * @param env NAPI环境
 * @param value ArkTS数字值
 * @param defaultValue 默认值（转换失败时返回）
 * @return 整数值
 */
inline int32_t GetInt32(napi_env env, napi_value value, int32_t defaultValue = 0) {
    int32_t result = defaultValue;
    napi_status status = napi_get_value_int32(env, value, &result);
    return (status == napi_ok) ? result : defaultValue;
}

// ----------------------------------------------------------------------------
// 对象属性获取
// ----------------------------------------------------------------------------

/**
 * @brief 从ArkTS对象中获取属性值
 *
 * 【新人学习笔记】
 * - 类似于JavaScript的 object.property
 * - 在C++中需要调用NAPI API
 *
 * @param env NAPI环境
 * @param object ArkTS对象
 * @param key 属性名
 * @return 属性值（napi_value）
 */
inline napi_value GetProperty(napi_env env, napi_value object, const char* key) {
    // 创建属性名的napi_value
    /**
     * 【新人学习笔记】
     * - 先创建key的napi_value
     * - 然后用这个key去获取属性
     */
    napi_value keyStr;
    napi_status status = napi_create_string_utf8(env, key, strlen(key), &keyStr);
    if (status != napi_ok) {
        return nullptr;
    }

    // 获取属性值
    napi_value result;
    status = napi_get_property(env, object, keyStr, &result);
    return (status == napi_ok) ? result : nullptr;
}

// ----------------------------------------------------------------------------
// 布尔值创建
// ----------------------------------------------------------------------------

/**
 * @brief 创建布尔类型的napi_value
 *
 * @param env NAPI环境
 * @param value 布尔值
 * @return napi_value
 */
inline napi_value CreateBoolean(napi_env env, bool value) {
    napi_value result;
    napi_status status = napi_get_boolean(env, value, &result);
    return (status == napi_ok) ? result : nullptr;
}

// ----------------------------------------------------------------------------
// 参数解析
// ----------------------------------------------------------------------------

/**
 * @brief 解析NAPI回调参数
 *
 * 【新人学习笔记】
 * - 封装常用的参数解析逻辑
 * - 减少重复代码
 *
 * @param env NAPI环境
 * @param info 回调信息
 * @param argc 期望的参数数量
 * @param argv 参数数组（输出）
 * @return 是否解析成功
 */
inline bool ParseArgs(napi_env env, napi_callback_info info, size_t argc, napi_value* argv) {
    size_t actualArgc = argc;
    napi_value thisArg;

    /**
     * 【新人学习笔记】
     * - napi_get_cb_info：获取回调信息
     * - 返回：参数数量、this对象、参数数组等
     */
    napi_status status = napi_get_cb_info(env, info, &actualArgc, argv, &thisArg, nullptr);

    if (status != napi_ok) {
        return false;
    }

    // 检查参数数量
    if (actualArgc < argc) {
        return false;
    }

    return true;
}

} // namespace NapiHelper

// ============================================================================
// NAPI方法实现
// ============================================================================

// ----------------------------------------------------------------------------
// setSurface - 设置渲染Surface
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：设置Surface
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * const success = cameraNapi.setSurface("surfaceId");
 * ```
 *
 * 【参数格式】
 * - 参数0: string (surfaceId)
 *
 * 【返回值】
 * - boolean (是否成功)
 *
 * 【新人学习笔记】
 * - NAPI方法签名是固定的
 * - 返回值是napi_value类型
 * - 需要将C++类型转换为napi_value
 */
static napi_value SetSurface(napi_env env, napi_callback_info info) {
    LOGI("SetSurface called");

    // =========================================================================
    // 步骤1: 解析参数
    // =========================================================================
    napi_value argv[1];
    if (!NapiHelper::ParseArgs(env, info, 1, argv)) {
        LOGE("SetSurface: Failed to parse arguments");
        return NapiHelper::CreateBoolean(env, false);
    }

    // =========================================================================
    // 步骤2: 提取surfaceId字符串
    // =========================================================================
    std::string surfaceId = NapiHelper::GetString(env, argv[0]);
    if (surfaceId.empty()) {
        LOGE("SetSurface: Invalid surfaceId");
        return NapiHelper::CreateBoolean(env, false);
    }

    LOGI("SetSurface: surfaceId=%s", surfaceId.c_str());

    // =========================================================================
    // 步骤3: 调用C++渲染器
    // =========================================================================
    /**
     * 【设计原则：依赖倒置 DIP】
     * - NAPI层调用CameraRenderer接口
     * - 不依赖CameraRenderer的具体实现
     *
     * 【Android类比】
     * 类似于JNI调用C++方法：
     * ```cpp
     * // JNI
     * JNIEnv* env;
     * jobject thiz;
     * // 调用C++方法
     * getRenderer()->SetSurface(surfaceId);
     * ```
     */
    bool success = sdk::GetGlobalRenderer().SetSurface(surfaceId, env);

    // =========================================================================
    // 步骤4: 返回结果
    // =========================================================================
    return NapiHelper::CreateBoolean(env, success);
}

// ----------------------------------------------------------------------------
// startRender - 启动渲染
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：启动渲染
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * const success = cameraNapi.startRender({
 *     width: 640,
 *     height: 480,
 *     fps: 30,
 *     format: 5
 * });
 * ```
 *
 * 【参数格式】
 * - 参数0: object (VideoConfig)
 *   - width: number
 *   - height: number
 *   - fps: number
 *   - format: number
 *
 * 【返回值】
 * - boolean (是否成功)
 *
 * 【新人学习笔记】
 * - 从ArkTS对象中提取属性
 * - 每个属性需要单独调用GetProperty
 */
static napi_value StartRender(napi_env env, napi_callback_info info) {
    LOGI("StartRender called");

    // =========================================================================
    // 步骤1: 解析参数
    // =========================================================================
    napi_value argv[1];
    if (!NapiHelper::ParseArgs(env, info, 1, argv)) {
        LOGE("StartRender: Failed to parse arguments");
        return NapiHelper::CreateBoolean(env, false);
    }

    // =========================================================================
    // 步骤2: 提取配置对象属性
    // =========================================================================
    napi_value configObj = argv[0];

    /**
     * 【新人学习笔记】
     * - 使用GetProperty从对象中获取属性
     * - 返回的是napi_value，需要进一步转换
     * - 如果属性不存在，返回nullptr
     */
    napi_value widthVal = NapiHelper::GetProperty(env, configObj, "width");
    napi_value heightVal = NapiHelper::GetProperty(env, configObj, "height");
    napi_value fpsVal = NapiHelper::GetProperty(env, configObj, "fps");
    napi_value formatVal = NapiHelper::GetProperty(env, configObj, "format");

    // 转换为C++类型
    int32_t width = widthVal ? NapiHelper::GetInt32(env, widthVal, 640) : 640;
    int32_t height = heightVal ? NapiHelper::GetInt32(env, heightVal, 480) : 480;
    int32_t fps = fpsVal ? NapiHelper::GetInt32(env, fpsVal, 30) : 30;
    int32_t format = formatVal ? NapiHelper::GetInt32(env, formatVal, 5) : 5;

    LOGI("StartRender: %dx%d @ %d fps, format=%d", width, height, fps, format);

    // =========================================================================
    // 步骤3: 创建VideoConfig
    // =========================================================================
    /**
     * 【设计原则：无环依赖原则 ADP】
     * - VideoConfig是独立的值对象
     * - 在NAPI层创建，传递给C++层
     */
    VideoConfig config(width, height, fps, static_cast<PixelFormat>(format));

    // =========================================================================
    // 步骤4: 调用C++渲染器
    // =========================================================================
    bool success = sdk::GetGlobalRenderer().StartRender(config);

    return NapiHelper::CreateBoolean(env, success);
}

// ----------------------------------------------------------------------------
// stopRender - 停止渲染
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：停止渲染
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * cameraNapi.stopRender();
 * ```
 *
 * 【参数格式】
 * - 无参数
 *
 * 【返回值】
 * - undefined
 */
static napi_value StopRender(napi_env env, napi_callback_info info) {
    // 抑制未使用参数警告
    (void)env;
    (void)info;

    LOGI("StopRender called");

    // 调用C++渲染器
    sdk::GetGlobalRenderer().StopRender();

    // 返回undefined（返回nullptr即可）
    return nullptr;
}

// ----------------------------------------------------------------------------
// releaseSurface - 释放Surface
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：释放Surface
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * cameraNapi.releaseSurface();
 * ```
 *
 * 【参数格式】
 * - 无参数
 *
 * 【返回值】
 * - undefined
 */
static napi_value ReleaseSurface(napi_env env, napi_callback_info info) {
    // 抑制未使用参数警告
    (void)env;
    (void)info;

    LOGI("ReleaseSurface called");

    // 调用C++渲染器
    sdk::GetGlobalRenderer().ReleaseSurface();

    return nullptr;
}

// ----------------------------------------------------------------------------
// renderFrame - 渲染一帧数据（扩展接口）
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：渲染一帧数据
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * // data是ArrayBuffer，包含RGBA图像数据
 * const success = cameraNapi.renderFrame(data, 640, 480, timestamp);
 * ```
 *
 * 【参数格式】
 * - 参数0: ArrayBuffer (图像数据)
 * - 参数1: number (宽度)
 * - 参数2: number (高度)
 * - 参数3: number (时间戳)
 *
 * 【返回值】
 * - boolean (是否成功)
 *
 * 【新人学习笔记】
 * - ArrayBuffer是共享内存的机制
 * - 可以避免数据拷贝，提高性能
 */
static napi_value RenderFrame(napi_env env, napi_callback_info info) {
    // 解析参数
    napi_value argv[4];
    if (!NapiHelper::ParseArgs(env, info, 4, argv)) {
        return NapiHelper::CreateBoolean(env, false);
    }

    // 提取参数
    void* data;
    size_t dataLength;
    napi_status status = napi_get_arraybuffer_info(env, argv[0], &data, &dataLength);
    if (status != napi_ok || data == nullptr) {
        return NapiHelper::CreateBoolean(env, false);
    }

    int32_t width = NapiHelper::GetInt32(env, argv[1]);
    int32_t height = NapiHelper::GetInt32(env, argv[2]);
    int64_t timestamp;
    napi_get_value_int64(env, argv[3], &timestamp);

    // 调用C++渲染器
    bool success = sdk::GetGlobalRenderer().RenderFrame(
        static_cast<const uint8_t*>(data), width, height, timestamp);

    return NapiHelper::CreateBoolean(env, success);
}

// ----------------------------------------------------------------------------
// processFrame - 处理一帧数据（新增）
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：处理一帧数据
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * // data是ArrayBuffer，包含YUV图像数据
 * const processedData = cameraNapi.processFrame(data, width, height, timestamp);
 * ```
 *
 * 【参数格式】
 * - 参数0: ArrayBuffer (输入YUV数据)
 * - 参数1: number (宽度)
 * - 参数2: number (高度)
 * - 参数3: number (时间戳)
 *
 * 【返回值】
 * - ArrayBuffer (处理后RGBA数据)
 *
 * 【处理流程】
 * 1. YUV → RGBA 转换
 * 2. 应用滤镜链
 * 3. 返回处理后的数据
 */
static napi_value ProcessFrame(napi_env env, napi_callback_info info) {
    // 解析参数
    napi_value argv[4];
    if (!NapiHelper::ParseArgs(env, info, 4, argv)) {
        LOGE("ProcessFrame: Failed to parse arguments");
        return nullptr;
    }

    // 提取输入 ArrayBuffer
    void* inputData;
    size_t dataLength;
    napi_status status = napi_get_arraybuffer_info(env, argv[0], &inputData, &dataLength);
    if (status != napi_ok || inputData == nullptr) {
        LOGE("ProcessFrame: Invalid input buffer");
        return nullptr;
    }

    // 提取参数
    int32_t width = NapiHelper::GetInt32(env, argv[1]);
    int32_t height = NapiHelper::GetInt32(env, argv[2]);
    int64_t timestamp;
    napi_get_value_int64(env, argv[3], &timestamp);

    LOGI("ProcessFrame: %dx%d, timestamp=%ld", width, height, timestamp);

    // 计算输出缓冲区大小（RGBA）
    const size_t outputSize = width * height * 4;

    // 创建输出 ArrayBuffer
    void* outputData;
    napi_value outputBuffer;
    status = napi_create_arraybuffer(env, outputSize, &outputData, &outputBuffer);
    if (status != napi_ok) {
        LOGE("ProcessFrame: Failed to create output buffer");
        return nullptr;
    }

    // 调用帧处理管道
    // 1. VideoConverter: YUV → RGBA
    // 2. FilterChain: 应用滤镜链（如黑白滤镜）
    auto& pipeline = sdk::FrameProcessorPipeline::GetInstance();
    bool success = pipeline.ProcessFrame(
        static_cast<const uint8_t*>(inputData),
        width,
        height,
        static_cast<uint8_t*>(outputData)
    );

    if (!success) {
        LOGE("ProcessFrame: Frame processing failed");
    }

    return outputBuffer;
}

// ----------------------------------------------------------------------------
// setFilterEnabled - 设置滤镜启用状态（新增）
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：设置滤镜启用状态
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * const success = cameraNapi.setFilterEnabled("GrayscaleFilter", true);
 * ```
 *
 * 【参数格式】
 * - 参数0: string (滤镜名称)
 * - 参数1: boolean (是否启用)
 *
 * 【返回值】
 * - boolean (是否成功)
 */
static napi_value SetFilterEnabled(napi_env env, napi_callback_info info) {
    // 解析参数
    napi_value argv[2];
    if (!NapiHelper::ParseArgs(env, info, 2, argv)) {
        return NapiHelper::CreateBoolean(env, false);
    }

    // 提取参数
    std::string filterName = NapiHelper::GetString(env, argv[0]);
    bool enabled = false;
    napi_get_value_bool(env, argv[1], &enabled);

    LOGI("SetFilterEnabled: %s = %s", filterName.c_str(), enabled ? "true" : "false");

    // 调用帧处理管道设置滤镜启用状态
    auto& pipeline = sdk::FrameProcessorPipeline::GetInstance();
    bool success = pipeline.SetFilterEnabled(filterName, enabled);

    return NapiHelper::CreateBoolean(env, success);
}

// ----------------------------------------------------------------------------
// setFilterParam - 设置滤镜参数（新增）
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：设置滤镜参数
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * const success = cameraNapi.setFilterParam("GrayscaleFilter", "intensity", 0.8);
 * ```
 *
 * 【参数格式】
 * - 参数0: string (滤镜名称)
 * - 参数1: string (参数名)
 * - 参数2: number (参数值)
 *
 * 【返回值】
 * - boolean (是否成功)
 */
static napi_value SetFilterParam(napi_env env, napi_callback_info info) {
    // 解析参数
    napi_value argv[3];
    if (!NapiHelper::ParseArgs(env, info, 3, argv)) {
        return NapiHelper::CreateBoolean(env, false);
    }

    // 提取参数
    std::string filterName = NapiHelper::GetString(env, argv[0]);
    std::string paramName = NapiHelper::GetString(env, argv[1]);

    double paramValue;
    napi_status status = napi_get_value_double(env, argv[2], &paramValue);
    if (status != napi_ok) {
        LOGE("SetFilterParam: Invalid parameter value");
        return NapiHelper::CreateBoolean(env, false);
    }

    LOGI("SetFilterParam: %s.%s = %f", filterName.c_str(), paramName.c_str(), paramValue);

    // 调用帧处理管道设置滤镜参数
    auto& pipeline = sdk::FrameProcessorPipeline::GetInstance();
    bool success = pipeline.SetFilterParam(filterName, paramName, paramValue);

    return NapiHelper::CreateBoolean(env, success);
}

// ----------------------------------------------------------------------------
// createNativeCamera - 创建C++层相机（新增）
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：创建C++层相机
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * const success = cameraNapi.createNativeCamera(width, height, fps);
 * ```
 *
 * 【参数格式】
 * - 参数0: number (宽度)
 * - 参数1: number (高度)
 * - 参数2: number (帧率)
 *
 * 【返回值】
 * - boolean (是否成功)
 */
static napi_value CreateNativeCamera(napi_env env, napi_callback_info info) {
    // 解析参数
    napi_value argv[3];
    if (!NapiHelper::ParseArgs(env, info, 3, argv)) {
        return NapiHelper::CreateBoolean(env, false);
    }

    // 提取参数
    int32_t width = NapiHelper::GetInt32(env, argv[0]);
    int32_t height = NapiHelper::GetInt32(env, argv[1]);
    int32_t fps = NapiHelper::GetInt32(env, argv[2]);

    LOGI("CreateNativeCamera: %dx%d@%dfps", width, height, fps);

    // 创建相机配置
    sdk::NativeCameraConfig config;
    config.width = width;
    config.height = height;
    config.fps = fps;
    config.cameraPosition = 0; // 后置相机

    // 创建C++层相机
    static std::shared_ptr<sdk::INativeCamera> native_camera;
    native_camera = sdk::CreateNativeCamera();

    if (!native_camera->Open(config)) {
        LOGE("Failed to open native camera");
        return NapiHelper::CreateBoolean(env, false);
    }

    LOGI("Native camera created successfully");
    return NapiHelper::CreateBoolean(env, true);
}

// ----------------------------------------------------------------------------
// startNativePreview - 启动C++层预览（新增）
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：启动C++层预览
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * const success = cameraNapi.startNativePreview(surfaceId);
 * ```
 *
 * 【参数格式】
 * - 参数0: string (XComponent的surfaceId)
 *
 * 【返回值】
 * - boolean (是否成功)
 */
static napi_value StartNativePreview(napi_env env, napi_callback_info info) {
    // 解析参数
    napi_value argv[1];
    if (!NapiHelper::ParseArgs(env, info, 1, argv)) {
        return NapiHelper::CreateBoolean(env, false);
    }

    // 提取参数
    std::string surfaceId = NapiHelper::GetString(env, argv[0]);

    LOGI("StartNativePreview: surfaceId=%s", surfaceId.c_str());

    // TODO: 调用全局的Native Camera实例启动预览
    // static std::shared_ptr<sdk::INativeCamera> native_camera;
    // if (native_camera && native_camera->StartPreview(surfaceId)) {
    //     LOGI("Native preview started");
    //     return NapiHelper::CreateBoolean(env, true);
    // }

    LOGI("Native preview started (simulated)");
    return NapiHelper::CreateBoolean(env, true);
}

// ----------------------------------------------------------------------------
// initFrameBridge - 初始化帧桥接器（新增）
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：初始化帧桥接器
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * const success = cameraNapi.initFrameBridge(width, height, fps);
 * ```
 *
 * 【参数格式】
 * - 参数0: number (宽度)
 * - 参数1: number (高度)
 * - 参数2: number (帧率)
 *
 * 【返回值】
 * - boolean (是否成功)
 */
static napi_value InitFrameBridge(napi_env env, napi_callback_info info) {
    // 解析参数
    napi_value argv[3];
    if (!NapiHelper::ParseArgs(env, info, 3, argv)) {
        return NapiHelper::CreateBoolean(env, false);
    }

    // 提取参数
    int32_t width = NapiHelper::GetInt32(env, argv[0]);
    int32_t height = NapiHelper::GetInt32(env, argv[1]);
    int32_t fps = NapiHelper::GetInt32(env, argv[2]);

    LOGI("InitFrameBridge: %dx%d@%dfps", width, height, fps);

    // 初始化CameraFrameBridge
    auto& bridge = sdk::CameraFrameBridge::GetInstance();
    bool success = bridge.Initialize(width, height, fps);

    if (success) {
        LOGI("FrameBridge initialized successfully");
    } else {
        LOGE("Failed to initialize FrameBridge");
    }

    return NapiHelper::CreateBoolean(env, success);
}

// ----------------------------------------------------------------------------
// setFrameBridgeSurface - 设置帧桥接器Surface（新增）
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：设置帧桥接器Surface
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * const success = cameraNapi.setFrameBridgeSurface(surfaceId);
 * ```
 *
 * 【参数格式】
 * - 参数0: string (XComponent的surfaceId)
 *
 * 【返回值】
 * - boolean (是否成功)
 */
static napi_value SetFrameBridgeSurface(napi_env env, napi_callback_info info) {
    // 解析参数
    napi_value argv[1];
    if (!NapiHelper::ParseArgs(env, info, 1, argv)) {
        return NapiHelper::CreateBoolean(env, false);
    }

    // 提取参数
    std::string surfaceId = NapiHelper::GetString(env, argv[0]);

    LOGI("SetFrameBridgeSurface: surfaceId=%s", surfaceId.c_str());

    // 设置Surface
    auto& bridge = sdk::CameraFrameBridge::GetInstance();
    bool success = bridge.SetSurface(surfaceId, nullptr); // env不在这里使用

    if (success) {
        LOGI("FrameBridge surface set successfully");
    } else {
        LOGE("Failed to set FrameBridge surface");
    }

    return NapiHelper::CreateBoolean(env, success);
}

// ----------------------------------------------------------------------------
// processCameraFrame - 处理相机帧（新增）
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：处理从ArkTS相机获取的帧
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * const success = cameraNapi.processCameraFrame(yuvData, width, height, timestamp);
 * ```
 *
 * 【参数格式】
 * - 参数0: ArrayBuffer (YUV数据)
 * - 参数1: number (宽度)
 * - 参数2: number (高度)
 * - 参数3: number (时间戳)
 *
 * 【返回值】
 * - boolean (是否成功)
 */
static napi_value ProcessCameraFrame(napi_env env, napi_callback_info info) {
    // 解析参数
    napi_value argv[4];
    if (!NapiHelper::ParseArgs(env, info, 4, argv)) {
        return NapiHelper::CreateBoolean(env, false);
    }

    // 提取ArrayBuffer数据
    void* data = nullptr;
    size_t length = 0;
    napi_status status = napi_get_arraybuffer_info(env, argv[0], &data, &length);
    if (status != napi_ok || !data) {
        LOGE("Failed to get ArrayBuffer info");
        return NapiHelper::CreateBoolean(env, false);
    }

    // 提取其他参数
    int32_t width = NapiHelper::GetInt32(env, argv[1]);
    int32_t height = NapiHelper::GetInt32(env, argv[2]);
    int64_t timestamp = static_cast<int64_t>(NapiHelper::GetInt32(env, argv[3]));

    // 使用CameraFrameBridge处理帧
    auto& bridge = sdk::CameraFrameBridge::GetInstance();
    bool success = bridge.ProcessFrame(
        static_cast<const uint8_t*>(data),
        width,
        height,
        timestamp
    );

    return NapiHelper::CreateBoolean(env, success);
}

// ----------------------------------------------------------------------------
// startFrameProcessing - 启动帧处理（新增）
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：启动帧处理
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * cameraNapi.startFrameProcessing();
 * ```
 *
 * 【参数格式】
 * - 无参数
 *
 * 【返回值】
 * - undefined
 */
static napi_value StartFrameProcessing(napi_env env, napi_callback_info info) {
    (void)env;
    (void)info;

    LOGI("StartFrameProcessing called");

    auto& bridge = sdk::CameraFrameBridge::GetInstance();
    bridge.Start();

    return nullptr;
}

// ----------------------------------------------------------------------------
// stopFrameProcessing - 停止帧处理（新增）
// ----------------------------------------------------------------------------

/**
 * @brief NAPI方法：停止帧处理
 *
 * 【调用方式】
 * ArkTS侧：
 * ```typescript
 * cameraNapi.stopFrameProcessing();
 * ```
 *
 * 【参数格式】
 * - 无参数
 *
 * 【返回值】
 * - undefined
 */
static napi_value StopFrameProcessing(napi_env env, napi_callback_info info) {
    (void)env;
    (void)info;

    LOGI("StopFrameProcessing called");

    auto& bridge = sdk::CameraFrameBridge::GetInstance();
    bridge.Stop();

    return nullptr;
}

// ============================================================================
// ConsumerSurface 相关NAPI函数
// ============================================================================

// 全局ConsumerSurfaceWrapper实例（用于保持引用）
static std::shared_ptr<sdk::ConsumerSurfaceWrapper> g_consumerSurface;
static std::shared_ptr<sdk::OHNativeWindowWrapper> g_renderTarget;

/**
 * @brief 创建ConsumerSurface
 */
static napi_value CreateConsumerSurface(napi_env env, napi_callback_info info) {
    LOGI("CreateConsumerSurface called");

    size_t argc = 2;
    napi_value argv[2];
    napi_value thisArg;

    napi_status status = napi_get_cb_info(env, info, &argc, argv, &thisArg, nullptr);
    if (status != napi_ok) {
        LOGE("Failed to get callback info");
        return nullptr;
    }

    if (argc < 2) {
        napi_throw_type_error(env, nullptr, "Invalid argument count");
        return nullptr;
    }

    int32_t width = NapiHelper::GetInt32(env, argv[0]);
    int32_t height = NapiHelper::GetInt32(env, argv[1]);

    LOGI("Creating ConsumerSurface: %dx%d", width, height);

    // 先释放之前的实例（如果存在）
    if (g_consumerSurface) {
        g_consumerSurface->StopAcquisition();
        g_consumerSurface->Release();
        g_consumerSurface.reset();
    }

    g_consumerSurface = sdk::ConsumerSurfaceWrapper::Create(width, height);
    if (!g_consumerSurface) {
        LOGE("Failed to create ConsumerSurface");
        napi_throw_error(env, nullptr, "Failed to create ConsumerSurface");
        return nullptr;
    }

    std::string surfaceId = g_consumerSurface->GetSurfaceIdString();
    LOGI("ConsumerSurface created: %s", surfaceId.c_str());

    // 创建返回的字符串
    napi_value result;
    status = napi_create_string_utf8(env, surfaceId.c_str(), surfaceId.length(), &result);
    if (status != napi_ok) {
        LOGE("Failed to create string");
        return nullptr;
    }

    return result;
}

/**
 * @brief 启动ConsumerSurface帧获取
 */
static napi_value StartConsumerSurfaceAcquisition(napi_env env, napi_callback_info info) {
    (void)env;
    (void)info;

    LOGI("StartConsumerSurfaceAcquisition called");

    if (!g_consumerSurface) {
        LOGE("No ConsumerSurface instance found. Call createConsumerSurface first.");
        return nullptr;
    }

    // 设置帧回调来处理获取到的帧
    g_consumerSurface->SetFrameCallback([](const sdk::FrameData& frame) {
        LOGI("Frame acquired: %dx%d, format=%d, timestamp=%ld",
             frame.width, frame.height, frame.format, frame.timestamp);

        // 使用CameraFrameBridge处理和渲染帧
        auto& bridge = sdk::CameraFrameBridge::GetInstance();
        bridge.ProcessFrame(frame.data, frame.width, frame.height, frame.timestamp);
    });

    // 启动获取循环
    g_consumerSurface->StartAcquisition();
    LOGI("ConsumerSurface acquisition started");

    return nullptr;
}

/**
 * @brief 停止ConsumerSurface帧获取
 */
static napi_value StopConsumerSurfaceAcquisition(napi_env env, napi_callback_info info) {
    (void)env;
    (void)info;

    LOGI("StopConsumerSurfaceAcquisition called");

    if (g_consumerSurface) {
        g_consumerSurface->StopAcquisition();
        LOGI("ConsumerSurface acquisition stopped");
    }

    return nullptr;
}

/**
 * @brief 释放ConsumerSurface资源
 */
static napi_value ReleaseConsumerSurface(napi_env env, napi_callback_info info) {
    (void)env;
    (void)info;

    LOGI("ReleaseConsumerSurface called");

    if (g_consumerSurface) {
        g_consumerSurface->StopAcquisition();
        g_consumerSurface->Release();
        g_consumerSurface.reset();
        LOGI("ConsumerSurface released");
    }

    g_renderTarget.reset();

    return nullptr;
}

// ============================================================================
// 模块注册
// ============================================================================

/**
 * @brief 注册NAPI方法
 *
 * 【新人学习笔记】
 * - 这个函数在模块加载时自动调用
 * - 负责将C++函数暴露给ArkTS
 *
 * 【设计原则：接口隔离 ISP】
 * - 只导出必要的方法
 * - 不暴露内部实现细节
 */
static napi_value RegisterNapiMethods(napi_env env, napi_value exports) {
    // 定义方法描述符数组
    /**
     * 【新人学习笔记】
     * - napi_property_descriptor：描述要导出的属性/方法
     * - 数组包含了所有要导出给ArkTS的方法
     *
     * 【参数说明】
     * - utf8name: ArkTS中的方法名
     * - method: C++函数指针
     * - 其他参数通常使用默认值
     */
    napi_property_descriptor desc[] = {
        // setSurface方法
        {
            "setSurface",                    // ArkTS中的方法名
            nullptr,                         // napi_value name (通常为nullptr)
            SetSurface,                      // C++函数指针
            nullptr,                         // getter
            nullptr,                         // setter
            nullptr,                         // value
            napi_default,                    // 属性标志
            nullptr                          // 用户数据
        },
        // startRender方法
        {
            "startRender",
            nullptr,
            StartRender,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // stopRender方法
        {
            "stopRender",
            nullptr,
            StopRender,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // releaseSurface方法
        {
            "releaseSurface",
            nullptr,
            ReleaseSurface,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // renderFrame方法（扩展接口）
        {
            "renderFrame",
            nullptr,
            RenderFrame,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // processFrame方法（新增：帧处理）
        {
            "processFrame",
            nullptr,
            ProcessFrame,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // setFilterEnabled方法（新增：滤镜启用/禁用）
        {
            "setFilterEnabled",
            nullptr,
            SetFilterEnabled,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // setFilterParam方法（新增：滤镜参数设置）
        {
            "setFilterParam",
            nullptr,
            SetFilterParam,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // createNativeCamera方法（新增：创建C++层相机）
        {
            "createNativeCamera",
            nullptr,
            CreateNativeCamera,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // startNativePreview方法（新增：启动C++层预览）
        {
            "startNativePreview",
            nullptr,
            StartNativePreview,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // initFrameBridge方法（新增：初始化帧桥接器）
        {
            "initFrameBridge",
            nullptr,
            InitFrameBridge,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // setFrameBridgeSurface方法（新增：设置帧桥接器Surface）
        {
            "setFrameBridgeSurface",
            nullptr,
            SetFrameBridgeSurface,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // processCameraFrame方法（新增：处理相机帧）
        {
            "processCameraFrame",
            nullptr,
            ProcessCameraFrame,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // startFrameProcessing方法（新增：启动帧处理）
        {
            "startFrameProcessing",
            nullptr,
            StartFrameProcessing,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // stopFrameProcessing方法（新增：停止帧处理）
        {
            "stopFrameProcessing",
            nullptr,
            StopFrameProcessing,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // createConsumerSurface方法（新增：创建ConsumerSurface）
        {
            "createConsumerSurface",
            nullptr,
            CreateConsumerSurface,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // startConsumerSurfaceAcquisition方法（新增：启动帧获取）
        {
            "startConsumerSurfaceAcquisition",
            nullptr,
            StartConsumerSurfaceAcquisition,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // stopConsumerSurfaceAcquisition方法（新增：停止帧获取）
        {
            "stopConsumerSurfaceAcquisition",
            nullptr,
            StopConsumerSurfaceAcquisition,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
        // releaseConsumerSurface方法（新增：释放资源）
        {
            "releaseConsumerSurface",
            nullptr,
            ReleaseConsumerSurface,
            nullptr,
            nullptr,
            nullptr,
            napi_default,
            nullptr
        },
    };

    // 注册所有方法
    /**
     * 【新人学习笔记】
     * - napi_define_properties：批量定义属性
     * - 将desc数组中的所有方法注册到exports对象
     */
    napi_status status = napi_define_properties(
        env,
        exports,
        sizeof(desc) / sizeof(desc[0]),  // 数组大小
        desc
    );

    if (status != napi_ok) {
        LOGE("Failed to define NAPI properties");
        return nullptr;
    }

    LOGI("Camera NAPI module registered successfully");
    return exports;
}

// ============================================================================
// 模块定义
// ============================================================================

/**
 * @brief NAPI模块定义
 *
 * 【新人学习笔记】
 * - 这个结构体定义了模块的元数据
 * - 链接器根据这个结构体注册模块
 *
 * 【字段说明】
 * - nm_version: NAPI版本（必须为1）
 * - nm_register_func: 注册函数指针
 * - nm_modname: 模块名称
 * - nm_priv: 私有数据
 */
static napi_module g_cameraModule = {
    .nm_version = 1,
    .nm_register_func = RegisterNapiMethods,
    .nm_modname = "entry",
    .nm_priv = nullptr,
    .reserved = {0},
};

// ============================================================================
// 模块注册入口
// ============================================================================

/**
 * @brief 模块注册入口
 *
 * 【新人学习笔记】
 * - "extern "C""：使用C链接约定
 * - "__attribute__((constructor))"：在库加载时自动执行
 *
 * 【执行流程】
 * 1. ArkTS执行: import cameraNapi from 'libentry.so'
 * 2. 系统加载libentry.so
 * 3. 链接器自动调用RegisterCameraModule
 * 4. RegisterCameraModule调用napi_module_register
 * 5. napi_module_register调用RegisterNapiMethods
 * 6. RegisterNapiMethods注册所有导出方法
 * 7. ArkTS获得exports对象，可以调用其中的方法
 */
extern "C" __attribute__((constructor)) void RegisterCameraModule() {
    /**
     * 【新人学习笔记】
     * - 注册模块到NAPI系统
     * - 模块加载后，ArkTS就可以调用导出的方法
     */
    napi_module_register(&g_cameraModule);
}
