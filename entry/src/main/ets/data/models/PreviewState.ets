/**
 * ============================================================================
 * PreviewState.ets - 相机预览状态数据模型
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义了相机预览的状态数据模型
 * 用于UI层显示预览状态信息
 *
 * 【设计原则应用】
 * 1. 【单一职责原则 SRP】
 *    - 只负责状态数据的存储
 *    - 不包含状态转换逻辑
 *
 * 2. 【接口隔离原则 ISP】
 *    - 只包含必要的状态信息
 *    - 不暴露内部实现细节
 *
 * 【新人学习笔记】
 * - "状态模型"：用于表示系统状态的数据类
 * - "不可变对象"：创建后不能修改的对象
 *
 * 【Android类比】
 * 类似于Android的LiveData或StateFlow中的数据类
 *
 * ============================================================================
 */

/**
 * @brief 预览状态枚举
 *
 * 【新人学习笔记】
 * - "枚举"：一组命名的常量
 * - 使代码更易读，避免使用魔法数字
 *
 * 【Android类比】
 * 类似于Android资源状态（IDLE, LOADING, SUCCESS, ERROR）
 */
export enum PreviewStateType {
  /**
   * 空闲状态
   * 预览尚未开始
   */
  IDLE = 'idle',

  /**
   * 初始化中
   * 正在设置Surface和配置
   */
  INITIALIZING = 'initializing',

  /**
   * 已准备
   * Surface已设置，等待开始预览
   */
  READY = 'ready',

  /**
   * 预览中
   * 正在渲染相机画面
   */
  PREVIEWING = 'previewing',

  /**
   * 已停止
   * 预览已停止，但资源未释放
   */
  STOPPED = 'stopped',

  /**
   * 错误状态
   * 发生了错误
   */
  ERROR = 'error'
}

/**
 * @brief PreviewState JSON表示接口
 *
 * 【新人学习笔记】
 * - 为toJson方法定义显式类型
 * - 满足ArkTS的类型要求
 */
export interface PreviewStateJson {
  stateType: PreviewStateType;
  message: string;
  error?: string;
  isPreviewing: boolean;
  isInitialized: boolean;
  hasError: boolean;
  frameCount?: number;
  resolution?: string;
}

/**
 * @brief 相机预览状态
 *
 * 【设计模式】值对象模式 (Value Object)
 * - 不可变对象（通过readonly属性保证）
 * - 通过值传递，不依赖身份
 * - 相同的状态被视为相等
 *
 * 【新人学习笔记】
 * - "readonly"：只读属性，创建后不能修改
 * - "?"：可选属性，可以为undefined
 * - "="：属性默认值
 *
 * 【Android类比】
 * 类似于Java的Record或Kotlin的Data Class
 */
export class PreviewState {
  // ==========================================================================
  // 只读属性 - 状态数据
  // ==========================================================================

  /**
   * 状态类型
   *
   * 【新人学习笔记】
   * - readonly表示这个属性只能在构造函数中设置
   * - 设置之后就不能修改
   * - 这保证了状态对象不会被意外修改
   */
  readonly stateType: PreviewStateType;

  /**
   * 状态消息
   * 用于UI显示
   */
  readonly message: string;

  /**
   * 错误信息（如果有）
   * 只在状态为ERROR时有值
   */
  readonly error?: string;

  /**
   * 是否正在预览
   * 便捷属性，用于快速判断
   */
  readonly isPreviewing: boolean;

  /**
   * 是否已初始化
   * 便捷属性，用于快速判断
   */
  readonly isInitialized: boolean;

  /**
   * 是否有错误
   * 便捷属性，用于快速判断
   */
  readonly hasError: boolean;

  /**
   * 帧计数（可选）
   * 用于显示已渲染的帧数
   */
  readonly frameCount?: number;

  /**
   * 当前分辨率（可选）
   * 用于显示预览分辨率
   */
  readonly resolution?: string;

  // ==========================================================================
  // 构造函数
  // ==========================================================================

  /**
   * @brief 构造函数
   *
   * 【新人学习笔记】
   * - 参数默认值：如果不传参数，使用默认值
   * - 可选参数：用?标记，可以不传
   *
   * @param stateType 状态类型
   * @param message 状态消息
   * @param error 错误信息
   * @param frameCount 帧计数
   * @param resolution 分辨率
   */
  private constructor(
    stateType: PreviewStateType,
    message: string,
    error?: string,
    frameCount?: number,
    resolution?: string
  ) {
    this.stateType = stateType;
    this.message = message;
    this.error = error;
    this.frameCount = frameCount;
    this.resolution = resolution;

    // 计算便捷属性
    this.isPreviewing = stateType === PreviewStateType.PREVIEWING;
    this.isInitialized =
      stateType === PreviewStateType.READY ||
      stateType === PreviewStateType.PREVIEWING ||
      stateType === PreviewStateType.STOPPED;
    this.hasError = stateType === PreviewStateType.ERROR;
  }

  // ==========================================================================
  // 静态工厂方法 - 创建各种状态
  // ==========================================================================

  /**
   * @brief 创建空闲状态
   *
   * @param message 状态消息
   * @return 空闲状态
   */
  static idle(message: string = '准备就绪'): PreviewState {
    return new PreviewState(PreviewStateType.IDLE, message);
  }

  /**
   * @brief 创建初始化中状态
   *
   * @param message 状态消息
   * @return 初始化中状态
   */
  static initializing(message: string = '初始化中...'): PreviewState {
    return new PreviewState(PreviewStateType.INITIALIZING, message);
  }

  /**
   * @brief 创建已准备状态
   *
   * @param resolution 分辨率（可选）
   * @return 已准备状态
   */
  static ready(resolution?: string): PreviewState {
    const message = resolution ? `已准备 (${resolution})` : '已准备';
    return new PreviewState(PreviewStateType.READY, message, undefined, undefined, resolution);
  }

  /**
   * @brief 创建预览中状态
   *
   * @param frameCount 帧计数（可选）
   * @param resolution 分辨率（可选）
   * @return 预览中状态
   */
  static previewing(frameCount?: number, resolution?: string): PreviewState {
    const message = resolution ? `预览中 (${resolution})` : '预览中';
    return new PreviewState(PreviewStateType.PREVIEWING, message, undefined, frameCount, resolution);
  }

  /**
   * @brief 创建已停止状态
   *
   * @param message 状态消息
   * @return 已停止状态
   */
  static stopped(message: string = '已停止'): PreviewState {
    return new PreviewState(PreviewStateType.STOPPED, message);
  }

  /**
   * @brief 创建错误状态
   *
   * @param error 错误信息
   * @return 错误状态
   */
  static error(error: string): PreviewState {
    return new PreviewState(PreviewStateType.ERROR, '发生错误', error);
  }

  // ==========================================================================
  // 实用方法
  // ==========================================================================

  /**
   * @brief 转换为字符串（用于日志）
   *
   * @return 字符串表示
   */
  toString(): string {
    if (this.hasError) {
      return `PreviewState[${this.stateType}]: ${this.message}, Error: ${this.error}`;
    }
    return `PreviewState[${this.stateType}]: ${this.message}`;
  }

  /**
   * @brief 转换为JSON
   *
   * @return JSON对象
   */
  toJson(): PreviewStateJson {
    const result: PreviewStateJson = {
      stateType: this.stateType,
      message: this.message,
      isPreviewing: this.isPreviewing,
      isInitialized: this.isInitialized,
      hasError: this.hasError
    };
    if (this.error) {
      result.error = this.error;
    }
    if (this.frameCount) {
      result.frameCount = this.frameCount;
    }
    if (this.resolution) {
      result.resolution = this.resolution;
    }
    return result;
  }

  /**
   * @brief 更新帧计数
   *
   * 【设计原则：不可变对象】
   * 不修改当前对象，而是返回新对象
   *
   * @param frameCount 新的帧计数
   * @return 新的状态对象
   */
  withFrameCount(frameCount: number): PreviewState {
    return new PreviewState(
      this.stateType,
      this.message,
      this.error,
      frameCount,
      this.resolution
    );
  }

  /**
   * @brief 转换为其他状态类型
   *
   * @param stateType 新的状态类型
   * @param message 新的消息（可选）
   * @return 新的状态对象
   */
  withStateType(stateType: PreviewStateType, message?: string): PreviewState {
    return new PreviewState(
      stateType,
      message || this.message,
      this.error,
      this.frameCount,
      this.resolution
    );
  }
}

/**
 * @brief 状态变化事件
 *
 * 【设计模式】观察者模式 (Observer Pattern)
 * - 当状态变化时发出事件
 * - UI层订阅状态变化事件
 *
 * 【新人学习笔记】
 * - "事件"：状态变化的通知
 * - "订阅"：注册监听器，当事件发生时收到通知
 */
export class StateChangeEvent {
  /**
   * 旧状态
   */
  readonly oldState: PreviewState;

  /**
   * 新状态
   */
  readonly newState: PreviewState;

  /**
   * 变化时间戳
   */
  readonly timestamp: number;

  constructor(oldState: PreviewState, newState: PreviewState) {
    this.oldState = oldState;
    this.newState = newState;
    this.timestamp = Date.now();
  }

  /**
   * @brief 获取变化描述
   *
   * @return 变化描述字符串
   */
  getTransitionDescription(): string {
    return `${this.oldState.stateType} -> ${this.newState.stateType}`;
  }
}

/**
 * @brief 状态变化类型
 *
 * 【新人学习笔记】
 * 定义可能的状态转换类型，便于UI处理不同情况
 */
export enum StateTransition {
  /** 初始化 */
  INIT = 'init',
  /** 开始预览 */
  START = 'start',
  /** 停止预览 */
  STOP = 'stop',
  /** 错误 */
  ERROR = 'error',
  /** 恢复 */
  RECOVER = 'recover'
}
