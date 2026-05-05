/**
 * ============================================================================
 * ICameraSourceFactory.ets - 相机数据源工厂接口
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义相机数据源的工厂接口
 *
 * 【设计原则应用】
 * 1. 【工厂方法模式 (Factory Method Pattern)】
 *    - 定义创建相机数据源的接口
 *    - 子类决定创建哪种实现
 *
 * 2. 【依赖倒置原则 DIP】
 *    - 高层模块依赖这个工厂接口
 *    - 不依赖具体的工厂实现
 *
 * 【新人学习笔记】
 * - "工厂"：创建对象的对象
 * - "解耦"：将创建逻辑与使用逻辑分离
 *
 * 【扩展性】
 * - 一期：PhoneCameraSourceFactory（手机摄像头）
 * - 二期：NetworkCameraSourceFactory（网络相机）
 *
 * 【Android类比】
 * 类似于 CameraX 的 ProcessCameraProvider
 *
 * ============================================================================
 */

import { ICameraSource } from './ICameraSource';
import { ICameraDevice } from '../model/CameraDevice';

/**
 * @brief 相机数据源工厂接口
 *
 * 【设计模式】抽象工厂模式 (Abstract Factory Pattern)
 * - 定义创建相机相关对象的接口
 * - 具体工厂可以创建不同的实现系列
 *
 * 【使用场景】
 * - 需要在运行时决定使用哪种相机实现
 * - 需要支持多种相机类型（手机、网络、外接）
 * - 需要方便地切换不同实现
 *
 * 【使用示例】
 * ```typescript
 * // 一期：使用手机摄像头工厂
 * const factory = new PhoneCameraSourceFactory();
 * const camera = factory.createCameraSource(surfaceId);
 *
 * // 二期：切换到网络相机工厂
 * const factory = new NetworkCameraSourceFactory('192.168.1.100', 8080);
 * const camera = factory.createCameraSource(surfaceId);
 * ```
 */
export interface ICameraSourceFactory {
  // ==========================================================================
  // 相机数据源创建
  // ==========================================================================

  /**
   * @brief 创建相机数据源
   *
   * 【工厂方法】
   * - 创建具体的 ICameraSource 实例
   * - 返回的对象已初始化并可用
   *
   * @param surfaceId XComponent 的 surfaceId
   * @return 相机数据源实例
   */
  createCameraSource(surfaceId: string): ICameraSource;

  // ==========================================================================
  // 设备查询
  // ==========================================================================

  /**
   * @brief 获取支持的相机列表
   *
   * 【用途】
   * - 显示相机选择界面
   * - 检查可用的相机设备
   * - 支持用户切换相机
   *
   * @return Promise<ICameraDevice[]> 相机设备信息列表
   */
  getSupportedCameras(): Promise<ICameraDevice[]>;

  /**
   * @brief 获取默认相机
   *
   * 【用途】
   * - 快速获取后置或前置相机
   * - 用于自动选择场景
   *
   * @param position 首选位置（后置/前置）
   * @return Promise<ICameraDevice | undefined> 默认相机，如果没有返回 undefined
   */
  getDefaultCamera(position?: 'back' | 'front'): Promise<ICameraDevice | undefined>;
}

// ============================================================================
// 工厂辅助类型
// ============================================================================

/**
 * @brief 工厂配置选项
 *
 * 【设计原则】
 * - 使用接口定义配置
 * - 便于扩展新的配置项
 */
export interface ICameraSourceFactoryConfig {
  /** Surface ID */
  surfaceId: string;

  /** 首选相机位置 */
  preferredPosition?: 'back' | 'front' | 'external';

  /** 是否需要自动对焦 */
  enableAutoFocus?: boolean;

  /** 自定义配置参数 */
  customConfig?: Record<string, Object>;
}

/**
 * @brief 工厂创建上下文
 *
 * 【设计模式】建造者模式 (Builder Pattern)
 * - 提供链式配置接口
 * - 简化复杂的对象创建
 *
 * 【使用示例】
 * ```typescript
 * const context = new FactoryContext()
 *   .setSurfaceId(surfaceId)
 *   .setPreferredPosition('back')
 *   .setEnableAutoFocus(true);
 *
 * const camera = factory.createWithContext(context);
 * ```
 */
export class FactoryContext implements ICameraSourceFactoryConfig {
  surfaceId: string;
  preferredPosition?: 'back' | 'front' | 'external';
  enableAutoFocus?: boolean;
  customConfig?: Record<string, Object>;

  constructor(surfaceId: string) {
    this.surfaceId = surfaceId;
    this.enableAutoFocus = true;
  }

  setPreferredPosition(position: 'back' | 'front' | 'external'): FactoryContext {
    this.preferredPosition = position;
    return this;
  }

  setEnableAutoFocus(enable: boolean): FactoryContext {
    this.enableAutoFocus = enable;
    return this;
  }

  setCustomConfig(config: Record<string, Object>): FactoryContext {
    this.customConfig = config;
    return this;
  }
}
