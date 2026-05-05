/**
 * ============================================================================
 * CameraManager.ets - 相机管理器（业务逻辑协调层）
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义了相机管理器，负责协调整个相机预览的业务逻辑
 * 它是连接ViewModel层和CameraService层的桥梁
 *
 * 【设计原则应用】
 * 1. 【单一职责原则 SRP】
 *    - 只负责协调业务逻辑
 *    - 不包含UI逻辑
 *    - 不包含数据持久化逻辑
 *
 * 2. 【依赖倒置原则 DIP】
 *    - 依赖ICameraService接口
 *    - 不依赖具体实现
 *
 * 3. 【接口隔离原则 ISP】
 *    - 只暴露必要的业务方法
 *    - 不暴露内部实现细节
 *
 * 4. 【迪米特法则 LoD】
 *    - 只与直接依赖的对象通信
 *    - 减少耦合
 *
 * 【架构升级】
 * - v1: 使用 ICameraSdk（C++ 渲染器）
 * - v2: 使用 ICameraService（可扩展的相机数据源）
 *   - 支持 PhoneCameraSource（手机摄像头）
 *   - 支持 NetworkCameraSource（网络相机，二期）
 *
 * 【新人学习笔记】
 * - "管理器"：协调多个对象的组件
 * - "依赖注入"：通过构造函数接收依赖
 * - "异步操作"：使用 Promise 处理异步
 *
 * 【Android类比】
 * 类似于Android的Repository或Manager类
 *
 * ============================================================================
 */

import { CameraConfig } from '../../data/models/CameraConfig';
import { PreviewState, PreviewStateType } from '../../data/models/PreviewState';
import { ICameraService } from '../../sdk/services/ICameraService';
import { CameraState, CameraError, ICameraEventListener } from '../../sdk/camera/CameraExports';

// ============================================================================
// 状态变化监听器
// ============================================================================

/**
 * @brief 状态变化监听器接口
 *
 * 【设计模式】观察者模式 (Observer Pattern)
 * - 当状态变化时通知所有监听器
 * - 支持多个监听器
 *
 * 【新人学习笔记】
 * - "监听器"：响应事件的对象
 * - "回调"：事件发生时调用的函数
 * - 例如：当状态变化时，onStateChange被调用
 *
 * 【Android类比】
 * 类似于Android的Listener或Observer接口
 */
export interface IStateChangeListener {
  /**
   * @brief 状态变化回调
   *
   * @param newState 新状态
   */
  onStateChange(newState: PreviewState): void;
}

// ============================================================================
// 相机管理器
// ============================================================================

/**
 * @brief 相机管理器
 *
 * 【设计模式】门面模式 (Facade Pattern)
 * - 为复杂的子系统提供简单的接口
 * - 隐藏内部实现细节
 *
 * 【设计模式】中介者模式 (Mediator Pattern)
 * - 协调多个对象之间的交互
 * - 减少对象之间的直接依赖
 *
 * 【设计原则：单一职责 SRP】
 * - 只负责业务逻辑的协调
 * - 不包含UI逻辑
 *
 * 【设计原则：依赖倒置 DIP】
 * - 依赖 ICameraService 接口
 * - 不依赖具体实现
 * - 便于测试和替换
 *
 * 【新人学习笔记】
 * - "管理器"：管理业务逻辑的类
 * - 协调服务、状态和通知
 * - 提供统一的业务接口
 *
 * 【Android类比】
 * 类似于Android的ViewModel或Repository
 */
export class CameraManager implements ICameraEventListener {
  // ==========================================================================
  // 私有成员变量
  // ==========================================================================

  /**
   * 相机服务
   *
   * 【设计原则：组合优于继承】
   * 使用组合（持有服务引用）而非继承
   */
  private readonly cameraService: ICameraService;

  /**
   * 当前状态
   */
  private currentState: PreviewState;

  /**
   * SurfaceId
   */
  private surfaceId: string = '';

  /**
   * 状态监听器列表
   *
   * 【设计模式：观察者模式】
   * 保存所有监听器的引用
   */
  private readonly stateListeners: Set<IStateChangeListener>;

  /**
   * 日志标签
   */
  private readonly TAG: string = 'CameraManager';

  // ==========================================================================
  // 构造函数
  // ==========================================================================

  /**
   * @brief 构造函数
   *
   * 【设计原则：依赖注入】
   * - 通过构造函数注入相机服务
   * - 便于测试和替换实现
   *
   * @param cameraService 相机服务
   */
  constructor(cameraService: ICameraService) {
    this.cameraService = cameraService;
    this.currentState = PreviewState.idle();
    this.stateListeners = new Set<IStateChangeListener>();

    // 注册相机事件监听
    this.cameraService.addEventListener(this);

    this.log('CameraManager created');
  }

  // ==========================================================================
  // 状态管理方法
  // ==========================================================================

  /**
   * @brief 获取当前状态
   *
   * 【设计原则：最小知识原则】
   * - 返回状态的副本或不可变版本
   * - 防止外部修改内部状态
   *
   * @return 当前状态
   */
  getCurrentState(): PreviewState {
    return this.currentState;
  }

  /**
   * @brief 添加状态监听器
   *
   * 【设计模式：观察者模式】
   * - 注册监听器
   * - 状态变化时通知所有监听器
   *
   * @param listener 监听器
   */
  addStateListener(listener: IStateChangeListener): void {
    this.stateListeners.add(listener);
    this.log(`State listener added, total: ${this.stateListeners.size}`);

    // 立即通知当前状态
    /**
     * 【设计原则：用户体验】
     * - 新注册的监听器立即收到当前状态
     * - 避免状态不一致
     */
    listener.onStateChange(this.currentState);
  }

  /**
   * @brief 移除状态监听器
   *
   * @param listener 监听器
   */
  removeStateListener(listener: IStateChangeListener): void {
    this.stateListeners.delete(listener);
    this.log(`State listener removed, total: ${this.stateListeners.size}`);
  }

  // ==========================================================================
  // Surface管理方法
  // ==========================================================================

  /**
   * @brief 设置Surface
   *
   * 【业务流程】
   * 1. 保存 surfaceId
   * 2. 初始化相机服务
   * 3. 更新状态
   *
   * @param surfaceId XComponent的surfaceId
   * @return 是否成功
   */
  async setSurface(surfaceId: string): Promise<boolean> {
    this.log(`setSurface called: ${surfaceId}`);

    // 更新状态为初始化中
    this.updateState(PreviewState.initializing('正在初始化相机...'));

    // 保存 surfaceId
    this.surfaceId = surfaceId;

    try {
      // 初始化相机服务
      const success = await this.cameraService.initialize(surfaceId);

      if (success) {
        // 初始化成功，更新状态为已准备
        this.updateState(PreviewState.ready());
        this.log('setSurface succeeded');
        return true;
      } else {
        // 初始化失败，更新状态为错误
        this.updateState(PreviewState.error('初始化相机失败'));
        this.logError('setSurface failed');
        return false;
      }

    } catch (error) {
      this.logError(`setSurface exception: ${JSON.stringify(error)}`);
      this.updateState(PreviewState.error(`初始化异常: ${JSON.stringify(error)}`));
      return false;
    }
  }

  /**
   * @brief 释放Surface
   *
   * 【业务流程】
   * 1. 先停止预览
   * 2. 释放相机服务
   * 3. 更新状态
   */
  async releaseSurface(): Promise<void> {
    this.log('releaseSurface called');

    try {
      // 先停止预览
      if (this.currentState.isPreviewing) {
        await this.stopPreview();
      }

      // 释放相机服务
      await this.cameraService.release();

      // 更新状态
      this.updateState(PreviewState.idle());

      this.log('releaseSurface succeeded');
    } catch (error) {
      this.logError(`releaseSurface exception: ${JSON.stringify(error)}`);
    }
  }

  // ==========================================================================
  // 预览控制方法
  // ==========================================================================

  /**
   * @brief 启动预览
   *
   * 【业务流程】
   * 1. 使用默认配置或指定配置
   * 2. 调用相机服务启动预览
   * 3. 处理结果
   * 4. 更新状态
   *
   * @param config 视频配置（可选）
   * @return 是否成功
   */
  async startPreview(config?: CameraConfig): Promise<boolean> {
    this.log('startPreview called');

    // 使用默认配置或指定配置
    const finalConfig = config ?? CameraConfig.vga();

    // 检查前置条件
    if (!this.surfaceId) {
      this.logError('startPreview: Surface not set');
      this.updateState(PreviewState.error('Surface未设置'));
      return false;
    }

    try {
      // 调用相机服务启动预览
      /**
       * 【设计原则：异步操作】
       * - 相机操作是异步的
       * - 使用 Promise 处理异步结果
       */
      const success = await this.cameraService.startPreview(finalConfig);

      // 处理结果
      if (success) {
        const resolution = `${finalConfig.width}x${finalConfig.height}`;
        this.updateState(PreviewState.previewing(undefined, resolution));
        this.log('startPreview succeeded');
        return true;
      } else {
        this.updateState(PreviewState.error('启动预览失败'));
        this.logError('startPreview failed');
        return false;
      }

    } catch (error) {
      this.logError(`startPreview exception: ${JSON.stringify(error)}`);
      this.updateState(PreviewState.error(`启动预览异常: ${JSON.stringify(error)}`));
      return false;
    }
  }

  /**
   * @brief 停止预览
   *
   * 【业务流程】
   * 1. 调用相机服务停止预览
   * 2. 更新状态
   */
  async stopPreview(): Promise<void> {
    this.log('stopPreview called');

    try {
      await this.cameraService.stopPreview();

      // 停止后回到已准备状态
      const config = this.cameraService.getCurrentConfig();
      let resolution: string | undefined = undefined;
      if (config) {
        resolution = `${config.width}x${config.height}`;
      }

      this.updateState(PreviewState.ready(resolution));
      this.log('stopPreview succeeded');
    } catch (error) {
      this.logError(`stopPreview exception: ${JSON.stringify(error)}`);
    }
  }

  /**
   * @brief 切换预览状态（启动/停止）
   *
   * 【设计原则：用户体验】
   * - 一个方法处理两种情况
   * - 根据当前状态自动切换
   */
  async togglePreview(): Promise<void> {
    if (this.currentState.isPreviewing) {
      await this.stopPreview();
    } else {
      await this.startPreview();
    }
  }

  // ==========================================================================
  // 配置管理方法
  // ==========================================================================

  /**
   * @brief 更新配置
   *
   * @param config 新配置
   * @return 是否成功
   */
  async updateConfig(config: CameraConfig): Promise<boolean> {
    this.log(`updateConfig called: ${config.toJson()}`);

    // 如果正在预览，需要先停止再启动
    const wasPreviewing = this.currentState.isPreviewing;

    if (wasPreviewing) {
      await this.stopPreview();
    }

    // 启动预览（会使用新配置）
    return await this.startPreview(config);
  }

  // ==========================================================================
  // ICameraEventListener 接口实现
  // ==========================================================================

  /**
   * @brief 相机状态变化回调
   *
   * 【设计模式】适配器模式
   * - 将 CameraState 适配为 PreviewState
   * - 转发给业务层监听器
   *
   * @param cameraState 相机状态
   */
  onStateChanged?(cameraState: CameraState): void {
    this.log(`Camera state changed: ${cameraState}`);

    // 可以根据相机状态更新预览状态
    // 这里我们主要依赖 startPreview/stopPreview 的返回结果来更新状态
    // 所以这个回调主要用于日志记录和调试
  }

  /**
   * @brief 相机错误回调
   *
   * @param error 错误信息
   */
  onError?(error: CameraError): void {
    this.logError(`Camera error: ${error.toString()}`);

    // 将相机错误转换为预览错误状态
    this.updateState(PreviewState.error(error.message));
  }

  // ==========================================================================
  // 私有辅助方法
  // ==========================================================================

  /**
   * @brief 更新状态并通知监听器
   *
   * 【设计原则：封装】
   * - 状态更新的统一入口
   * - 自动通知所有监听器
   *
   * @param newState 新状态
   */
  private updateState(newState: PreviewState): void {
    const oldState = this.currentState;
    this.currentState = newState;

    // 通知所有监听器
    /**
     * 【新人学习笔记】
     * - 遍历所有监听器
     * - 调用每个监听器的回调方法
     */
    this.stateListeners.forEach(listener => {
      try {
        listener.onStateChange(newState);
      } catch (error) {
        this.logError(`Error in state listener: ${JSON.stringify(error)}`);
      }
    });

    // 记录状态转换
    this.log(`State changed: ${oldState.stateType} -> ${newState.stateType}`);
  }

  /**
   * @brief 记录日志
   *
   * @param message 日志消息
   */
  private log(message: string): void {
    console.info(`[${this.TAG}] ${message}`);
  }

  /**
   * @brief 记录错误日志
   *
   * @param message 错误消息
   */
  private logError(message: string): void {
    console.error(`[${this.TAG}] ${message}`);
  }
}

// ============================================================================
// 导出便捷函数
// ============================================================================

/**
 * @brief 创建相机管理器
 *
 * @param cameraService 相机服务
 * @return 相机管理器
 */
export function createCameraManager(cameraService: ICameraService): CameraManager {
  return new CameraManager(cameraService);
}
