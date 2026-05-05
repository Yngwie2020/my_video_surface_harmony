/**
 * ============================================================================
 * CameraEvent.ets - 相机事件定义
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义相机的事件系统和监听器
 *
 * 【设计原则】
 * - 单一职责：只负责事件相关定义
 * - 观察者模式：定义事件监听和发布
 *
 * 【依赖关系】
 * - 依赖 CameraState（状态变化事件）
 * - 依赖 CameraError（错误事件）
 *
 * ============================================================================
 */

import { CameraState } from './CameraState';
import { CameraError } from './CameraError';

// ============================================================================
// 相机事件类型
// ============================================================================

/**
 * @brief 相机事件类型
 *
 * 【新人学习笔记】
 * - 定义相机发出的事件类型
 * - 监听器可以订阅这些事件
 */
export enum CameraEventType {
  /** 状态变化 */
  STATE_CHANGED = 'state_changed',

  /** 错误发生 */
  ERROR = 'error',

  /** 新帧可用 */
  FRAME_AVAILABLE = 'frame_available'
}

// ============================================================================
// 相机事件监听器接口
// ============================================================================

/**
 * @brief 相机事件监听器接口
 *
 * 【设计模式】观察者模式 (Observer Pattern)
 * - 监听相机事件
 * - 当事件发生时回调
 *
 * 【新人学习笔记】
 * - 使用可选属性（?）表示方法可选
 * - 监听器可以选择性实现感兴趣的方法
 *
 * 【使用示例】
 * ```typescript
 * class MyListener implements ICameraEventListener {
 *   onStateChanged(newState: CameraState): void {
 *     console.log('状态变为:', newState);
 *   }
 *   // onError 是可选的
 * }
 * ```
 */
export interface ICameraEventListener {
  /**
   * @brief 状态变化回调
   *
   * @param newState 新状态
   */
  onStateChanged?(newState: CameraState): void;

  /**
   * @brief 错误回调
   *
   * @param error 错误信息
   */
  onError?(error: CameraError): void;
}

// ============================================================================
// 相机事件数据
// ============================================================================

/**
 * @brief 相机事件数据接口
 *
 * 【设计原则】显式类型定义
 * - 避免 any 类型
 * - 定义不同事件对应的数据类型
 */
export interface CameraEventData {
  state?: CameraState;
  error?: CameraError;
  frameCount?: number;
}

// ============================================================================
// 相机事件类
// ============================================================================

/**
 * @brief 相机事件
 *
 * 【新人学习笔记】
 * - 封装相机发出的所有事件
 * - 包含事件类型和相关数据
 *
 * 【使用示例】
 * ```typescript
 * const event = new CameraEvent(CameraEventType.STATE_CHANGED, {
 *   state: CameraState.OPENED
 * });
 * ```
 */
export class CameraEvent {
  readonly type: CameraEventType;
  readonly data?: CameraEventData;

  constructor(type: CameraEventType, data?: CameraEventData) {
    this.type = type;
    this.data = data;
  }

  /**
   * @brief 创建状态变化事件
   */
  static stateChanged(state: CameraState): CameraEvent {
    return new CameraEvent(CameraEventType.STATE_CHANGED, { state });
  }

  /**
   * @brief 创建错误事件
   */
  static error(error: CameraError): CameraEvent {
    return new CameraEvent(CameraEventType.ERROR, { error });
  }

  /**
   * @brief 创建帧可用事件
   */
  static frameAvailable(frameCount: number): CameraEvent {
    return new CameraEvent(CameraEventType.FRAME_AVAILABLE, { frameCount });
  }
}
