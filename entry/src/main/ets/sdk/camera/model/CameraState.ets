/**
 * ============================================================================
 * CameraState.ets - 相机状态定义
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义相机的生命周期状态
 *
 * 【设计原则】
 * - 单一职责：只负责状态定义
 * - 状态机模式：定义完整的状态转换图
 *
 * 【状态转换图】
 * ```
 * IDLE -> OPENING -> OPENED -> STARTING_PREVIEW -> PREVIEWING
 *  ^                                    |
 *  |------------------------------------|
 *   (stopPreview)
 *
 * 任意状态 -> ERROR (错误发生)
 * ```
 *
 * ============================================================================
 */

/**
 * @brief 相机状态枚举
 *
 * 【新人学习笔记】
 * - 定义相机的生命周期状态
 * - 用于状态管理和错误处理
 * - 每个状态都有明确的含义
 */
export enum CameraState {
  /** 空闲状态 - 相机未初始化 */
  IDLE = 'idle',

  /** 正在打开相机 */
  OPENING = 'opening',

  /** 已打开 - 相机已就绪，可以开始预览 */
  OPENED = 'opened',

  /** 正在启动预览 */
  STARTING_PREVIEW = 'starting_preview',

  /** 预览中 - 正在接收和发送帧数据 */
  PREVIEWING = 'previewing',

  /** 正在停止预览 */
  STOPPING_PREVIEW = 'stopping_preview',

  /** 正在关闭相机 */
  CLOSING = 'closing',

  /** 错误状态 */
  ERROR = 'error'
}

/**
 * @brief 状态转换规则
 *
 * 【设计模式】状态模式 (State Pattern)
 * - 定义合法的状态转换
 * - 防止非法状态转换
 */
export class StateTransition {
  /**
   * @brief 检查状态转换是否合法
   *
   * @param from 当前状态
   * @param to 目标状态
   * @return 是否合法
   */
  static isValid(from: CameraState, to: CameraState): boolean {
    // 允许的转换规则
    const transitions: Record<CameraState, CameraState[]> = {
      [CameraState.IDLE]: [CameraState.OPENING],
      [CameraState.OPENING]: [CameraState.OPENED, CameraState.ERROR],
      [CameraState.OPENED]: [CameraState.STARTING_PREVIEW, CameraState.CLOSING],
      [CameraState.STARTING_PREVIEW]: [CameraState.PREVIEWING, CameraState.ERROR],
      [CameraState.PREVIEWING]: [CameraState.STOPPING_PREVIEW, CameraState.CLOSING],
      [CameraState.STOPPING_PREVIEW]: [CameraState.OPENED],
      [CameraState.CLOSING]: [CameraState.IDLE],
      // 任何状态都可以转换到错误状态
      [CameraState.ERROR]: []
    };

    // 错误状态可以从任何状态进入
    if (to === CameraState.ERROR) {
      return true;
    }

    // 检查是否在允许的转换列表中
    const allowed = transitions[from];
    return allowed ? allowed.includes(to) : false;
  }

  /**
   * @brief 获取状态的显示名称
   *
   * @param state 状态
   * @return 显示名称
   */
  static getDisplayName(state: CameraState): string {
    const names: Record<CameraState, string> = {
      [CameraState.IDLE]: '空闲',
      [CameraState.OPENING]: '正在打开',
      [CameraState.OPENED]: '已打开',
      [CameraState.STARTING_PREVIEW]: '正在启动预览',
      [CameraState.PREVIEWING]: '预览中',
      [CameraState.STOPPING_PREVIEW]: '正在停止预览',
      [CameraState.CLOSING]: '正在关闭',
      [CameraState.ERROR]: '错误'
    };
    return names[state] || '未知';
  }
}
