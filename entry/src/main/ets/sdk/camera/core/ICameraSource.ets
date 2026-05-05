/**
 * ============================================================================
 * ICameraSource.ets - 相机数据源抽象接口
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义相机数据源的核心接口
 * 这是相机模块最重要的接口，位于依赖层次的最高层
 *
 * 【设计原则应用】
 * 1. 【依赖倒置原则 DIP】
 *    - 高层模块依赖这个抽象接口
 *    - 不依赖具体的相机实现
 *
 * 2. 【开闭原则 OCP】
 *    - 对扩展开放：可以添加新的相机实现
 *    - 对修改关闭：添加新实现不需要修改现有代码
 *
 * 3. 【接口隔离原则 ISP】
 *    - 只定义相机操作的必要方法
 *    - 不包含无关的功能
 *
 * 【设计模式】
 * - 策略模式 (Strategy Pattern): 定义相机数据获取的策略
 * - 模板方法模式 (Template Method Pattern): 定义相机操作的流程
 *
 * ============================================================================
 */

import { CameraConfig } from '../../../data/models/CameraConfig';
import { CameraState } from '../model/CameraState';
import { CameraError } from '../model/CameraError';
import { ICameraEventListener } from '../model/CameraEvent';
import { FrameCallback } from '../types/CameraTypes';

/**
 * @brief 相机数据源抽象接口
 *
 * 【新人学习笔记】
 * - "接口"：定义行为契约
 * - "实现"：具体的行为
 * - "多态"：同一接口，不同实现
 *
 * 【实现示例】
 * - PhoneCameraSource: 手机摄像头实现
 * - NetworkCameraSource: 网络相机实现（二期）
 * - ExternalCameraSource: 外接相机实现（二期）
 *
 * 【Android类比】
 * 类似于 CameraX 的 LifecycleCamera 或 Camera2 API 的封装
 *
 * 【生命周期流程】
 * ```
 * IDLE -> open() -> OPENED -> startPreview() -> PREVIEWING
 *                                  |
 *                            stopPreview()
 *                                  ↓
 *                               OPENED -> close() -> IDLE
 * ```
 */
export interface ICameraSource {
  // ==========================================================================
  // 生命周期管理
  // ==========================================================================

  /**
   * @brief 打开相机
   *
   * 【操作说明】
   * - 初始化相机资源
   * - 请求相机权限（如果需要）
   * - 将状态变为 OPENED
   *
   * 【异步操作】
   * - 返回 Promise，异步执行
   * - 成功返回 true，失败返回 false
   *
   * @return Promise<boolean> 是否成功
   */
  open(): Promise<boolean>;

  /**
   * @brief 关闭相机
   *
   * 【操作说明】
   * - 停止预览（如果正在预览）
   * - 释放相机资源
   * - 将状态变为 IDLE
   *
   * 【幂等性】
   * - 可以多次调用
   * - 不会产生副作用
   *
   * @return Promise<void>
   */
  close(): Promise<void>;

  // ==========================================================================
  // 预览控制
  // ==========================================================================

  /**
   * @brief 启动预览
   *
   * 【操作说明】
   * - 配置相机参数
   * - 开始捕获视频帧
   * - 将状态变为 PREVIEWING
   *
   * @param config 视频配置
   * @return Promise<boolean> 是否成功
   */
  startPreview(config: CameraConfig): Promise<boolean>;

  /**
   * @brief 停止预览
   *
   * @return Promise<void>
   */
  stopPreview(): Promise<void>;

  // ==========================================================================
  // 状态查询
  // ==========================================================================

  /**
   * @brief 获取当前状态
   *
   * @return 当前状态
   */
  getState(): CameraState;

  /**
   * @brief 获取最后的错误
   *
   * @return 最后的错误，如果没有错误返回 undefined
   */
  getLastError(): CameraError | undefined;

  // ==========================================================================
  // 帧数据回调
  // ==========================================================================

  /**
   * @brief 设置帧数据回调
   *
   * 【设计模式】回调模式
   * - 当相机产生新帧时调用回调
   * - 回调在 ArkTS 线程执行
   *
   * @param callback 帧数据回调函数，传入 null 表示取消回调
   */
  setFrameCallback(callback: FrameCallback | null): void;

  // ==========================================================================
  // 事件监听
  // ==========================================================================

  /**
   * @brief 添加事件监听器
   *
   * @param listener 监听器
   */
  addEventListener(listener: ICameraEventListener): void;

  /**
   * @brief 移除事件监听器
   *
   * @param listener 监听器
   */
  removeEventListener(listener: ICameraEventListener): void;

  // ==========================================================================
  // 资源释放
  // ==========================================================================

  /**
   * @brief 释放资源
   *
   * 【调用时机】
   * - 页面销毁时
   * - 不再需要相机时
   *
   * @return Promise<void>
   */
  release(): Promise<void>;
}
