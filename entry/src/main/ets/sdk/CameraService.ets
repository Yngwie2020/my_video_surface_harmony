/**
 * ============================================================================
 * CameraService.ets - 相机服务实现
 * ============================================================================
 *
 * 【文件说明】
 * 本文件实现了相机服务接口，使用可扩展的 ICameraSource 接口
 * 支持手机摄像头、网络相机、外部相机等多种数据源
 *
 * 【设计原则应用】
 * 1. 【依赖倒置原则 DIP】
 *    - 依赖 ICameraSource 接口
 *    - 依赖 ICameraService 接口
 *    - 不依赖具体的相机实现
 *
 * 2. 【开闭原则 OCP】
 *    - 对扩展开放：可以添加新的相机实现
 *    - 对修改关闭：添加新实现不需要修改此服务
 *
 * 3. 【单一职责原则 SRP】
 *    - 只负责相机的生命周期管理
 *    - 不包含业务逻辑
 *    - 不包含UI逻辑
 *
 * 【架构设计】
 * - 此服务替代了原来的 CameraSdkWrapper
 * - 使用 ICameraSource 接口，支持多种相机实现
 * - 一期：PhoneCameraSource（手机摄像头）
 * - 二期：NetworkCameraSource（网络相机）
 *
 * ============================================================================
 */

import { CameraConfig } from '../data/models/CameraConfig';
import {
  ICameraSource,
  ICameraSourceFactory,
  CameraState,
  CameraError,
  FrameCallback,
  ICameraEventListener
} from './camera/CameraExports';
import { ICameraService } from './services/ICameraService';

// ============================================================================
// 相机服务实现
// ============================================================================

/**
 * @brief 相机服务实现
 *
 * 【设计模式】门面模式 (Facade Pattern)
 * - 为复杂的相机子系统提供简单的接口
 * - 隐藏 ICameraSource 的复杂性
 *
 * 【设计模式】观察者模式 (Observer Pattern)
 * - 监听相机事件
 * - 转发给业务层
 *
 * 【设计原则：依赖倒置 DIP】
 * - 依赖 ICameraSource 接口
 * - 不依赖具体的相机实现
 *
 * 【设计原则：单一职责 SRP】
 * - 只负责相机的生命周期管理
 * - 不包含业务逻辑
 *
 * 【新人学习笔记】
 * - "服务"：提供特定功能的组件
 * - "门面"：简化复杂接口的设计模式
 * - "依赖注入"：通过构造函数接收依赖
 */
export class CameraService implements ICameraService, ICameraEventListener {
  // ==========================================================================
  // 私有成员变量
  // ==========================================================================

  /** 相机数据源工厂 */
  private readonly cameraFactory: ICameraSourceFactory;

  /** 相机数据源（延迟初始化） */
  private cameraSource: ICameraSource | null = null;

  /** SurfaceId */
  private surfaceId: string = '';

  /** 当前配置 */
  private currentConfig: CameraConfig | null = null;

  /** 是否已初始化 */
  private initialized: boolean = false;

  /** 日志标签 */
  private readonly TAG: string = 'CameraService';

  // ==========================================================================
  // 构造函数
  // ==========================================================================

  /**
   * @brief 构造函数
   *
   * 【设计原则：依赖注入】
   * - 通过构造函数注入相机工厂
   * - 便于测试和替换
   *
   * @param cameraFactory 相机数据源工厂
   */
  constructor(cameraFactory: ICameraSourceFactory) {
    this.cameraFactory = cameraFactory;
    this.log('CameraService created');
  }

  // ==========================================================================
  // ICameraService 接口实现
  // ==========================================================================

  /**
   * @brief 初始化相机
   *
   * 【实现步骤】
   * 1. 创建相机数据源
   * 2. 打开相机
   * 3. 注册事件监听
   *
   * @param surfaceId XComponent 的 surfaceId
   * @return Promise<boolean> 是否成功
   */
  async initialize(surfaceId: string): Promise<boolean> {
    this.log('initialize called');

    if (this.initialized) {
      this.log('Already initialized');
      return true;
    }

    this.surfaceId = surfaceId;

    try {
      // 步骤1: 创建相机数据源
      /**
       * 【设计模式：工厂模式】
       * - 使用工厂创建相机数据源
       * - 隐藏创建细节
       */
      this.cameraSource = this.cameraFactory.createCameraSource(this.surfaceId);

      // 步骤2: 注册事件监听
      this.cameraSource.addEventListener(this);

      // 步骤3: 打开相机
      const success = await this.cameraSource.open();

      if (success) {
        this.initialized = true;
        this.log('initialize succeeded');
      } else {
        const error = this.cameraSource.getLastError();
        this.logError(`initialize failed: ${error?.toString()}`);
      }

      return success;

    } catch (error) {
      this.logError(`initialize exception: ${JSON.stringify(error)}`);
      return false;
    }
  }

  /**
   * @brief 启动预览
   *
   * @param config 视频配置
   * @return Promise<boolean> 是否成功
   */
  async startPreview(config: CameraConfig): Promise<boolean> {
    this.log(`startPreview called: ${config.toJson()}`);

    // 前置条件检查
    if (!this.cameraSource) {
      this.logError('startPreview: cameraSource not initialized');
      return false;
    }

    if (!config.isValid()) {
      this.logError('startPreview: Invalid config');
      return false;
    }

    try {
      const success = await this.cameraSource.startPreview(config);

      if (success) {
        this.currentConfig = config;
        this.log('startPreview succeeded');
      } else {
        const error = this.cameraSource.getLastError();
        this.logError(`startPreview failed: ${error?.toString()}`);
      }

      return success;

    } catch (error) {
      this.logError(`startPreview exception: ${JSON.stringify(error)}`);
      return false;
    }
  }

  /**
   * @brief 停止预览
   *
   * @return Promise<void>
   */
  async stopPreview(): Promise<void> {
    this.log('stopPreview called');

    if (!this.cameraSource) {
      this.log('stopPreview: cameraSource not initialized');
      return;
    }

    try {
      await this.cameraSource.stopPreview();
      this.currentConfig = null;
      this.log('stopPreview succeeded');
    } catch (error) {
      this.logError(`stopPreview exception: ${JSON.stringify(error)}`);
    }
  }

  /**
   * @brief 释放资源
   *
   * @return Promise<void>
   */
  async release(): Promise<void> {
    this.log('release called');

    if (!this.cameraSource) {
      this.log('release: cameraSource not initialized');
      return;
    }

    try {
      await this.cameraSource.release();
      this.cameraSource = null;
      this.initialized = false;
      this.currentConfig = null;
      this.log('release succeeded');
    } catch (error) {
      this.logError(`release exception: ${JSON.stringify(error)}`);
    }
  }

  /**
   * @brief 是否正在预览
   *
   * @return 是否正在预览
   */
  isPreviewing(): boolean {
    if (!this.cameraSource) {
      return false;
    }
    return this.cameraSource.getState() === CameraState.PREVIEWING;
  }

  /**
   * @brief 获取当前配置
   *
   * @return 当前配置
   */
  getCurrentConfig(): CameraConfig | null {
    return this.currentConfig;
  }

  /**
   * @brief 添加事件监听器
   *
   * @param listener 监听器
   */
  addEventListener(listener: ICameraEventListener): void {
    if (this.cameraSource) {
      this.cameraSource.addEventListener(listener);
    }
  }

  /**
   * @brief 移除事件监听器
   *
   * @param listener 监听器
   */
  removeEventListener(listener: ICameraEventListener): void {
    if (this.cameraSource) {
      this.cameraSource.removeEventListener(listener);
    }
  }

  // ==========================================================================
  // ICameraEventListener 接口实现（转发事件）
  // ==========================================================================

  /**
   * @brief 状态变化回调
   *
   * @param newState 新状态
   */
  onStateChanged?(newState: CameraState): void {
    this.log(`Camera state changed: ${newState}`);
    // 可以在这里添加额外的状态处理逻辑
  }

  /**
   * @brief 错误回调
   *
   * @param error 错误信息
   */
  onError?(error: CameraError): void {
    this.logError(`Camera error: ${error.toString()}`);
    // 可以在这里添加额外的错误处理逻辑
  }

  // ==========================================================================
  // 私有辅助方法
  // ==========================================================================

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
 * @brief 创建相机服务
 *
 * 【设计原则：依赖注入】
 * - 注入相机工厂
 * - 返回配置好的服务
 *
 * @param cameraFactory 相机数据源工厂
 * @return 相机服务
 */
export function createCameraService(cameraFactory: ICameraSourceFactory): CameraService {
  return new CameraService(cameraFactory);
}
