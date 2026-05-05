/**
 * index.d.ts
 *
 * ============================================================================
 * 【NAPI TypeScript 类型定义】
 * ============================================================================
 *
 * 这个文件定义了 NAPI 模块的 TypeScript 接口，使 ArkTS 能够正确调用
 * Native C++ 方法并获得类型检查和智能提示。
 *
 * 【Android 类比】这类似于：
 * 1. Java 侧的 native 方法声明：public native void setSurface(String surfaceId);
 * 2. javah 生成的 JNI 头文件：JNIEXPORT void JNICALL Java_..._setSurface(...);
 * 3. ButterKnife/ViewBinding 的注解处理器生成类型安全的绑定代码
 *
 * ============================================================================
 * 【工作流程】
 * ============================================================================
 *
 * 1. 开发者在 .d.ts 文件中定义接口
 * 2. 鸿蒙构建工具 (hvigor) 读取 .d.ts 文件
 * 3. 自动生成 NAPI 绑定代码（C++ 到 JS 的胶水代码）
 * 4. ArkTS 编译器使用这些类型进行类型检查
 * 5. 运行时，ArkTS 调用通过 NAPI 桥接到 C++
 *
 * ============================================================================
 */

/**
 * @brief 视频配置接口
 *
 * 【Android 类比】类似于 Java 的 POJO 或 Kotlin 的 data class：
 *
 * Java:
 * -----
 * public static class VideoConfig {
 *     public int width;
 *     public int height;
 *     public int fps;
 *     public int format;
 * }
 *
 * Kotlin:
 * -------
 * data class VideoConfig(
 *     val width: Int,
 *     val height: Int,
 *     val fps: Int,
 *     val format: Int
 * )
 */
export interface VideoConfig {
  /**
   * 视频宽度（像素）
   * 常见值：640, 720, 1280, 1920
   */
  width: number;

  /**
   * 视频高度（像素）
   * 常见值：480, 720, 1080
   */
  height: number;

  /**
   * 帧率（FPS）
   * 常见值：24, 30, 60
   */
  fps: number;

  /**
   * 像素格式
   * 5 = RGBA_8888 (WINDOW_FORMAT_RGBA_8888)
   * 2 = YUV_420 (WINDOW_FORMAT_YUV_420)
   */
  format: number;
}

/**
 * @brief NAPI 模块接口
 *
 * 【Android 类比】这相当于一个包含 native 方法的 Java 类：
 *
 * Java:
 * -----
 * public class CameraNapi {
 *     /**
 *      * 设置 XComponent 的 Native Window
 *      * @param surfaceId XComponent 的 ID
 *      * @return 是否设置成功
 *      *\/
 *     public static native boolean setSurface(String surfaceId);
 *
 *     /**
 *      * 启动视频流渲染
 *      * @param config 视频配置
 *      * @return 是否启动成功
 *      *\/
 *     public static native boolean startRender(VideoConfig config);
 *
 *     /**
 *      * 停止视频流渲染
 *      *\/
 *     public static native void stopRender();
 *
 *     /**
 *      * 释放 Native Window 资源
 *      *\/
 *     public static native void releaseSurface();
 * }
 *
 * Kotlin:
 * -------
 * object CameraNapi {
 *     external fun setSurface(surfaceId: String): Boolean
 *     external fun startRender(config: VideoConfig): Boolean
 *     external fun stopRender()
 *     external fun releaseSurface()
 * }
 *
 * ============================================================================
 * 【调用示例】
 * ============================================================================
 *
 * ```typescript
 * import cameraNapi from 'libentry.so';
 *
 * // 设置 Native Window
 * const success = cameraNapi.setSurface("XComponentId");
 * if (!success) {
 *     console.error("Failed to set surface");
 *     return;
 * }
 *
 * // 启动渲染
 * const config: VideoConfig = {
 *     width: 640,
 *     height: 480,
 *     fps: 30,
 *     format: 5  // RGBA_8888
 * };
 * cameraNapi.startRender(config);
 *
 * // 停止渲染
 * cameraNapi.stopRender();
 *
 * // 释放资源
 * cameraNapi.releaseSurface();
 * ```
 */
export interface CameraNapi {
  /**
   * 设置 XComponent 的 Native Window
   *
   * 【调用时机】在 XComponent 的 onLoad 回调中调用
   *
   * 【参数说明】
   * @param surfaceId XComponent 组件的 ID
   *                  从 XComponentController.getXComponentId() 获取
   *
   * 【返回值】
   * @returns true 设置成功，false 设置失败
   *
   * 【Android 类比】类似于 SurfaceHolder.Callback 的 surfaceCreated()
   */
  setSurface(surfaceId: string): boolean;

  /**
   * 启动视频流渲染
   *
   * 【调用时机】在 setSurface 成功后调用
   *
   * 【参数说明】
   * @param config 视频配置参数
   *
   * 【返回值】
   * @returns true 启动成功，false 启动失败
   *
   * 【Android 类比】类似于 Camera.startPreview()
   */
  startRender(config: VideoConfig): boolean;

  /**
   * 停止视频流渲染
   *
   * 【调用时机】
   * - 页面销毁时
   * - 暂停预览时
   *
   * 【线程安全】可以安全地从任意线程调用
   *
   * 【Android 类比】类似于 Camera.stopPreview()
   */
  stopRender(): void;

  /**
   * 释放 Native Window 资源
   *
   * 【调用时机】在 XComponent 的 onDestroy 回调中调用
   *
   * 【重要】必须调用此方法释放资源，否则会导致内存泄漏
   *
   * 【Android 类比】类似于 Surface.release()
   */
  releaseSurface(): void;

  /**
   * 渲染一帧数据（扩展接口）
   *
   * 【调用时机】
   * - 接收网络视频流时手动渲染
   * - 渲染本地视频文件
   *
   * 【参数说明】
   * @param data 图像数据（ArrayBuffer，RGBA格式）
   * @param width 图像宽度
   * @param height 图像高度
   * @param timestamp 时间戳（微秒）
   *
   * 【返回值】
   * @returns true 渲染成功，false 渲染失败
   */
  renderFrame(data: ArrayBuffer, width: number, height: number, timestamp: number): boolean;
}

/**
 * 默认导出 NAPI 模块
 *
 * 【使用方式】
 * ```typescript
 * import cameraNapi from 'libentry.so';
 *
 * // 或者
 * import * as cameraNapi from 'libentry.so';
 * ```
 */
declare const cameraNapi: CameraNapi;
export default cameraNapi;
