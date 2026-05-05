/**
 * ============================================================================
 * CameraViewModel.ets - 相机视图模型
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义了相机预览的ViewModel
 * 它是UI层和业务逻辑层之间的桥梁
 *
 * 【设计原则应用】
 * 1. 【单一职责原则 SRP】
 *    - 只负责UI状态管理和业务逻辑调用
 *    - 不包含UI渲染代码
 *    - 不包含具体业务逻辑实现
 *
 * 2. 【依赖倒置原则 DIP】
 *    - 依赖CameraManager接口
 *    - 不依赖具体实现
 *
 * 3. 【接口隔离原则 ISP】
 *    - 只暴露UI需要的方法和状态
 *    - 不暴露业务实现细节
 *
 * 4. 【迪米特法则 LoD】
 *    - 只与CameraManager通信
 *    - 不直接访问SDK或UseCase
 *
 * 【架构升级 v2】
 * - 使用 CameraService（可扩展的相机数据源）
 * - 支持 PhoneCameraSource（手机摄像头）
 * - 异步操作（Promise-based）
 *
 * 【新人学习笔记】
 * - "ViewModel"：视图模型，连接UI和业务逻辑
 * - "状态"：UI需要显示的数据
 * - "异步操作"：使用 Promise 和 async/await
 *
 * 【Android类比】
 * 类似于Android的ViewModel或Jetpack Compose的ViewModel
 *
 * ============================================================================
 */

import { CameraConfig, ConfigPresets, ResolutionPreset } from '../data/models/CameraConfig';
import { PreviewState, PreviewStateType } from '../data/models/PreviewState';
import { CameraManager, IStateChangeListener } from '../business/managers/CameraManager';

// ============================================================================
// UI状态 - 用于UI渲染
// ============================================================================

/**
 * @brief UI状态
 *
 * 【设计模式】状态模式 (State Pattern)
 * - 封装UI的所有状态
 * - 便于UI渲染和状态判断
 *
 * 【新人学习笔记】
 * - "@State"是ArkTS的装饰器，表示这个变量是响应式的
 * - 但这里我们定义的是普通类型，ViewModel会转换为@State
 *
 * 【Android类比】
 * 类似于Android的LiveData或StateFlow
 */
export interface CameraUiState {
  /** 状态消息 */
  statusMessage: string;

  /** 是否正在预览 */
  isPreviewing: boolean;

  /** 是否已准备（可以启动预览） */
  isReady: boolean;

  /** 是否有错误 */
  hasError: boolean;

  /** 错误信息 */
  errorMessage: string;

  /** 当前分辨率 */
  resolution: string;

  /** 帧计数 */
  frameCount: number;

  /** 是否可以切换预览状态 */
  canTogglePreview: boolean;

  /** 是否正在初始化 */
  isInitializing: boolean;
}

// ============================================================================
// 相机ViewModel
// ============================================================================

/**
 * @brief 相机ViewModel
 *
 * 【设计模式】观察者模式 (Observer Pattern)
 * - 观察CameraManager的状态变化
 * - 更新UI状态
 *
 * 【设计模式】适配器模式 (Adapter Pattern)
 * - 将业务状态适配为UI状态
 * - 提供UI友好的接口
 *
 * 【设计原则：单一职责 SRP】
 * - 只负责UI状态管理和业务调用
 * - 不包含UI渲染代码
 *
 * 【设计原则：依赖倒置 DIP】
 * - 依赖CameraManager
 * - 不依赖具体的业务实现
 *
 * 【新人学习笔记】
 * - "ViewModel"：专门为UI设计的数据模型
 * - 将业务数据转换为UI需要的数据
 * - 提供UI可以调用的方法
 * - 处理异步操作
 *
 * 【Android类比】
 * 类似于Android的ViewModel或MVVM架构的ViewModel
 */
export class CameraViewModel implements IStateChangeListener {
  // ==========================================================================
  // 私有成员变量
  // ==========================================================================

  /**
   * 相机管理器
   *
   * 【设计原则：组合优于继承】
   * 使用组合（持有管理器引用）而非继承
   */
  private readonly manager: CameraManager;

  /**
   * 当前UI状态
   *
   * 【新人学习笔记】
   * - 这是ViewModel的内部状态
   * - 通过getState()暴露给UI层
   * - UI层会将这些值转换为@State变量
   */
  private uiState: CameraUiState;

  /**
   * 当前选择的配置预设
   */
  private currentPreset: ResolutionPreset;

  /**
   * 日志标签
   */
  private readonly TAG: string = 'CameraViewModel';

  /**
   * 状态更新回调
   *
   * 【新人学习笔记】
   * - 当状态变化时，调用这个回调
   * - UI层会注册这个回调来更新UI
   */
  private onStateUpdateCallback?: () => void;

  // ==========================================================================
  // 构造函数
  // ==========================================================================

  /**
   * @brief 构造函数
   *
   * 【设计原则：依赖注入】
   * - 通过构造函数注入CameraManager
   * - 依赖注入由工厂函数 createCameraViewModel() 处理
   * - UI层不应直接创建ViewModel，应使用工厂函数
   *
   * 【分层架构】
   * - UI层(Index.ets)只调用 createCameraViewModel()
   * - 不需要知道CameraManager、CameraService等底层依赖
   * - 符合迪米特法则：UI层只与ViewModel通信
   *
   * @param manager 相机管理器（由工厂函数注入）
   */
  constructor(manager: CameraManager) {
    this.manager = manager;
    this.uiState = this.createInitialUiState();
    this.currentPreset = ResolutionPreset.VGA;

    // 注册状态监听
    /**
     * 【设计模式：观察者模式】
     * - ViewModel监听Manager的状态变化
     * - 状态变化时更新UI状态
     */
    this.manager.addStateListener(this);

    this.log('CameraViewModel created');
  }

  // ==========================================================================
  // 生命周期方法
  // ==========================================================================

  /**
   * @brief 清理资源
   *
   * 【设计原则：RAII】
   * - 在组件销毁时调用
   * - 移除监听器，避免内存泄漏
   *
   * 【新人学习笔记】
   * - "onCleared"：ViewModel清理方法
   * - 类似于Android的onCleared
   * - 在组件aboutToDisappear时调用
   */
  async onCleared(): Promise<void> {
    this.log('onCleared called');

    // 移除状态监听
    this.manager.removeStateListener(this);

    // 释放Surface
    await this.manager.releaseSurface();
  }

  // ==========================================================================
  // IStateChangeListener实现
  // ==========================================================================

  /**
   * @brief 状态变化回调
   *
   * 【设计模式】观察者模式
   * - 当Manager的状态变化时调用
   * - 更新UI状态
   * - 通知UI层更新
   *
   * @param newState 新状态
   */
  onStateChange(newState: PreviewState): void {
    this.log(`onStateChange: ${newState.stateType}`);

    // 更新UI状态
    this.uiState = this.previewStateToUiState(newState);

    // 通知UI层更新
    /**
     * 【新人学习笔记】
     * - 调用UI层注册的回调
     * - UI层会更新@State变量
     * - ArkTS会自动重新渲染UI
     */
    if (this.onStateUpdateCallback) {
      this.onStateUpdateCallback();
    }
  }

  // ==========================================================================
  // UI状态获取方法
  // ==========================================================================

  /**
   * @brief 获取当前UI状态
   *
   * 【设计原则：不可变数据】
   * - 返回状态的引用（ArkTS不支持对象展开）
   * - UI层只读取值，不修改对象
   *
   * @return UI状态
   */
  getState(): CameraUiState {
    return this.uiState;
  }

  /**
   * @brief 设置状态更新回调
   *
   * 【设计模式】回调模式
   * - UI层注册回调
   * - 状态变化时通知UI层
   *
   * @param callback 回调函数
   */
  setStateUpdateCallback(callback: () => void): void {
    this.onStateUpdateCallback = callback;
  }

  // ==========================================================================
  // Surface管理方法（UI调用）
  // ==========================================================================

  /**
   * @brief 设置Surface
   *
   * 【UI调用时机】
   * - XComponent的onLoad回调中调用
   *
   * @param surfaceId XComponent的surfaceId
   * @return Promise<boolean> 是否成功
   */
  async setSurface(surfaceId: string): Promise<boolean> {
    this.log(`setSurface called: ${surfaceId}`);

    // 更新UI状态为初始化中
    this.uiState.isInitializing = true;
    this.notifyStateUpdate();

    try {
      const result = await this.manager.setSurface(surfaceId);
      return result;
    } finally {
      this.uiState.isInitializing = false;
    }
  }

  /**
   * @brief 释放Surface
   *
   * 【UI调用时机】
   * - 页面aboutToDisappear中调用
   */
  async releaseSurface(): Promise<void> {
    this.log('releaseSurface called');
    await this.manager.releaseSurface();
  }

  // ==========================================================================
  // 预览控制方法（UI调用）
  // ==========================================================================

  /**
   * @brief 启动预览
   *
   * 【UI调用时机】
   * - 用户点击"启动预览"按钮
   *
   * @param preset 分辨率预设（可选）
   * @return Promise<boolean> 是否成功
   */
  async startPreview(preset?: ResolutionPreset): Promise<boolean> {
    this.log('startPreview called');

    // 保存预设
    if (preset) {
      this.currentPreset = preset;
    }

    // 根据预设创建配置
    const config = CameraConfig.fromPreset(this.currentPreset);

    // 调用管理器启动预览
    return await this.manager.startPreview(config);
  }

  /**
   * @brief 停止预览
   *
   * 【UI调用时机】
   * - 用户点击"停止预览"按钮
   */
  async stopPreview(): Promise<void> {
    this.log('stopPreview called');
    await this.manager.stopPreview();
  }

  /**
   * @brief 切换预览状态
   *
   * 【UI调用时机】
   * - 用户点击"切换预览"按钮
   */
  async togglePreview(): Promise<void> {
    this.log('togglePreview called');
    await this.manager.togglePreview();
  }

  // ==========================================================================
  // 配置管理方法（UI调用）
  // ==========================================================================

  /**
   * @brief 更新分辨率预设
   *
   * @param preset 新的预设
   * @return Promise<boolean> 是否成功
   */
  async updateResolution(preset: ResolutionPreset): Promise<boolean> {
    this.log(`updateResolution called: ${preset}`);

    this.currentPreset = preset;
    const config = CameraConfig.fromPreset(preset);

    // 如果正在预览，会自动重启
    return await this.manager.updateConfig(config);
  }

  /**
   * @brief 获取当前预设
   *
   * @return 当前预设
   */
  getCurrentPreset(): ResolutionPreset {
    return this.currentPreset;
  }

  /**
   * @brief 获取可用的预设列表
   *
   * @return 预设列表
   */
  getAvailablePresets(): ResolutionPreset[] {
    return [
      ResolutionPreset.VGA,
      ResolutionPreset.HD,
      ResolutionPreset.FULL_HD,
      ResolutionPreset.UHD_4K
    ];
  }

  /**
   * @brief 获取预设的显示名称
   *
   * @param preset 预设
   * @return 显示名称
   */
  getPresetDisplayName(preset: ResolutionPreset): string {
    switch (preset) {
      case ResolutionPreset.VGA:
        return 'VGA (640x480)';
      case ResolutionPreset.HD:
        return 'HD (1280x720)';
      case ResolutionPreset.FULL_HD:
        return 'Full HD (1920x1080)';
      case ResolutionPreset.UHD_4K:
        return '4K (3840x2160)';
      default:
        return 'Unknown';
    }
  }

  // ==========================================================================
  // 私有辅助方法
  // ==========================================================================

  /**
   * @brief 创建初始UI状态
   *
   * @return 初始UI状态
   */
  private createInitialUiState(): CameraUiState {
    return {
      statusMessage: '初始化中...',
      isPreviewing: false,
      isReady: false,
      hasError: false,
      errorMessage: '',
      resolution: '',
      frameCount: 0,
      canTogglePreview: false,
      isInitializing: true
    };
  }

  /**
   * @brief 将PreviewState转换为CameraUiState
   *
   * 【设计模式】适配器模式
   * - 将业务状态适配为UI状态
   * - 提取UI需要的信息
   *
   * @param previewState 预览状态
   * @return UI状态
   */
  private previewStateToUiState(previewState: PreviewState): CameraUiState {
    return {
      statusMessage: previewState.message,
      isPreviewing: previewState.isPreviewing,
      isReady: previewState.stateType === PreviewStateType.READY,
      hasError: previewState.hasError,
      errorMessage: previewState.error || '',
      resolution: previewState.resolution || '',
      frameCount: previewState.frameCount || 0,
      canTogglePreview:
        previewState.stateType === PreviewStateType.READY ||
        previewState.stateType === PreviewStateType.PREVIEWING,
      isInitializing: previewState.stateType === PreviewStateType.INITIALIZING
    };
  }

  /**
   * @brief 通知状态更新
   *
   * 【设计模式】观察者模式
   * - 当UI状态变化时调用回调
   * - 触发UI重新渲染
   */
  private notifyStateUpdate(): void {
    if (this.onStateUpdateCallback) {
      this.onStateUpdateCallback();
    }
  }

  /**
   * @brief 记录日志
   *
   * @param message 日志消息
   */
  private log(message: string): void {
    console.info(`[${this.TAG}] ${message}`);
  }
}

// ============================================================================
// 导出工厂函数
// ============================================================================

/**
 * @brief 创建相机ViewModel（带依赖注入）
 *
 * 【设计原则：依赖注入 + 测试友好】
 * - 允许注入自定义的CameraManager（便于测试）
 * - 生产环境应使用 DIContainer.getCameraViewModel()
 *
 * 【分层架构说明】
 * - 此工厂函数只负责创建ViewModel，不负责创建下层依赖
 * - 下层依赖的创建由 DIContainer 统一管理
 * - 这样避免了ViewModel层直接依赖Service层
 *
 * 【使用方式】
 * 生产环境：使用 getCameraViewModel() 从 DIContainer 获取
 * 测试环境：使用此函数注入 Mock 的 CameraManager
 *
 * @param manager 相机管理器（由外部注入）
 * @return 相机ViewModel
 */
export function createCameraViewModel(manager: CameraManager): CameraViewModel {
  return new CameraViewModel(manager);
}

/**
 * @brief 创建相机ViewModel的便捷工厂（已弃用）
 *
 * @deprecated 请使用 DIContainer.getCameraViewModel() 或 getCameraViewModel()
 *
 * 【弃用原因】
 * - 此函数在ViewModel层创建Service层依赖，违反分层架构
 * - 应该使用 DIContainer 来管理所有依赖注入
 */
export function createCameraViewModelLegacy(): CameraViewModel {
  // 此函数已弃用，请使用 DIContainer
  console.warn('[createCameraViewModelLegacy] This function is deprecated. Use DIContainer.getCameraViewModel() instead.');
  throw new Error('createCameraViewModelLegacy is deprecated. Please use DIContainer.getCameraViewModel() or getCameraViewModel().');
}
