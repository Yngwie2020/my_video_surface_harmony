/**
 * ============================================================================
 * CameraError.ets - 相机错误定义
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义相机的错误类型和错误处理
 *
 * 【设计原则】
 * - 单一职责：只负责错误定义和处理
 * - 工厂模式：提供便捷的错误创建方法
 *
 * ============================================================================
 */

/**
 * @brief 相机错误类型
 *
 * 【新人学习笔记】
 * - 定义明确的错误类型
 * - 便于错误处理和用户提示
 * - 每种错误都有对应的处理策略
 */
export enum CameraErrorType {
  /** 未授权 - 缺少相机权限 */
  PERMISSION_DENIED = 'permission_denied',

  /** 设备忙 - 相机被其他应用占用 */
  DEVICE_BUSY = 'device_busy',

  /** 设备不存在 - 没有可用的相机 */
  DEVICE_NOT_FOUND = 'device_not_found',

  /** 配置错误 - 不支持的配置参数 */
  CONFIG_ERROR = 'config_error',

  /** Surface 错误 - Surface 未设置或已释放 */
  SURFACE_ERROR = 'surface_error',

  /** 未知错误 */
  UNKNOWN = 'unknown'
}

/**
 * @brief 相机错误信息
 *
 * 【设计模式】工厂模式 (Factory Pattern)
 * - 提供便捷的静态方法创建常见错误
 * - 封装错误类型和描述
 *
 * 【新人学习笔记】
 * - 使用静态工厂方法创建错误实例
 * - 保证错误创建的一致性
 *
 * 【使用示例】
 * ```typescript
 * const error = CameraError.permissionDenied();
 * const error2 = CameraError.deviceNotFound("后置摄像头不可用");
 * ```
 */
export class CameraError {
  readonly type: CameraErrorType;
  readonly message: string;
  readonly code?: number;

  constructor(type: CameraErrorType, message: string, code?: number) {
    this.type = type;
    this.message = message;
    this.code = code;
  }

  // ==========================================================================
  // 静态工厂方法
  // ==========================================================================

  /**
   * @brief 创建权限错误
   */
  static permissionDenied(message: string = '缺少相机权限'): CameraError {
    return new CameraError(CameraErrorType.PERMISSION_DENIED, message);
  }

  /**
   * @brief 创建设备忙错误
   */
  static deviceBusy(message: string = '相机被其他应用占用'): CameraError {
    return new CameraError(CameraErrorType.DEVICE_BUSY, message);
  }

  /**
   * @brief 创建设备未找到错误
   */
  static deviceNotFound(message: string = '没有可用的相机'): CameraError {
    return new CameraError(CameraErrorType.DEVICE_NOT_FOUND, message);
  }

  /**
   * @brief 创建配置错误
   */
  static configError(message: string): CameraError {
    return new CameraError(CameraErrorType.CONFIG_ERROR, message);
  }

  /**
   * @brief 创建 Surface 错误
   */
  static surfaceError(message: string): CameraError {
    return new CameraError(CameraErrorType.SURFACE_ERROR, message);
  }

  /**
   * @brief 创建未知错误
   */
  static unknown(message: string): CameraError {
    return new CameraError(CameraErrorType.UNKNOWN, message);
  }

  // ==========================================================================
  // 实例方法
  // ==========================================================================

  /**
   * @brief 转换为字符串
   */
  toString(): string {
    return `CameraError[${this.type}]: ${this.message}`;
  }

  /**
   * @brief 是否为特定类型
   */
  isOfType(type: CameraErrorType): boolean {
    return this.type === type;
  }

  /**
   * @brief 是否为权限错误
   */
  isPermissionDenied(): boolean {
    return this.type === CameraErrorType.PERMISSION_DENIED;
  }

  /**
   * @brief 是否可恢复
   */
  isRecoverable(): boolean {
    // 某些错误是可恢复的
    return this.type === CameraErrorType.DEVICE_BUSY ||
           this.type === CameraErrorType.CONFIG_ERROR;
  }
}
