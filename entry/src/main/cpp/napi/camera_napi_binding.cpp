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
#include "core/video_config.h"
#include <napi/native_api.h>
#include <cstring>

// ============================================================================
// 日志宏定义
// ============================================================================
#define LOG_TAG "CameraNAPI"
#define LOGI(fmt, ...) printf("[I][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)
#define LOGE(fmt, ...) printf("[E][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)
#define LOGW(fmt, ...) printf("[W][%s] " fmt "\n", LOG_TAG, ##__VA_ARGS__)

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
