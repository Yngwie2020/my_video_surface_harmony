/**
 * ============================================================================
 * ICameraConfigRepository.ets - 相机配置仓库接口
 * ============================================================================
 *
 * 【文件说明】
 * 定义相机配置持久化的接口，遵循依赖倒置原则
 *
 * 【设计原则应用】
 * 1. 【依赖倒置原则 DIP】
 *    - 高层模块依赖此抽象接口
 *    - 不依赖具体的持久化实现
 *
 * 2. 【接口隔离原则 ISP】
 *    - 只定义配置持久化的必要方法
 *
 * 【设计模式】
 * - 仓储模式 (Repository Pattern): 抽象数据访问逻辑
 *
 * 【新人学习笔记】
 * - "仓库"：封装数据访问逻辑的组件
 * - "持久化"：将数据保存到存储设备，应用关闭后数据仍然存在
 *
 * 【Android类比】
 * 类似于 Android 的 SharedPreferences 或 DataStore
 *
 * ============================================================================
 */

import { CameraConfig } from '../models/CameraConfig';
import { CameraPosition } from '../../sdk/camera/CameraExports';

/**
 * @brief 用户偏好设置
 *
 * 【说明】
 * 存储用户的使用偏好，用于恢复上次的配置
 */
export interface UserPreferences {
  /** 首选摄像头位置 */
  preferredCameraPosition: 'back' | 'front' | 'external';

  /** 默认分辨率预设 */
  defaultResolutionPreset: string;

  /** 默认帧率 */
  defaultFps: number;

  /** 是否启用硬件加速 */
  enableHardwareAcceleration: boolean;

  /** 缓冲区数量 */
  bufferCount: number;
}

/**
 * @brief 相机配置仓库接口
 *
 * 【设计模式】仓储模式 (Repository Pattern)
 * - 封装数据访问逻辑
 * - 提供统一的数据操作接口
 *
 * 【职责】
 * - 保存用户偏好设置
 * - 读取用户偏好设置
 * - 保存上次的相机配置
 * - 读取上次的相机配置
 * - 清除所有持久化数据
 */
export interface ICameraConfigRepository {
  // ==========================================================================
  // 用户偏好设置
  // ==========================================================================

  /**
   * @brief 保存用户偏好设置
   *
   * @param preferences 用户偏好设置
   * @return Promise<void>
   */
  saveUserPreferences(preferences: UserPreferences): Promise<void>;

  /**
   * @brief 获取用户偏好设置
   *
   * @return Promise<UserPreferences> 用户偏好设置，如果不存在返回默认值
   */
  getUserPreferences(): Promise<UserPreferences>;

  // ==========================================================================
  // 相机配置
  // ==========================================================================

  /**
   * @brief 保存相机配置
   *
   * 【用途】
   * - 保存用户最后使用的配置
   * - 下次启动时恢复
   *
   * @param config 相机配置
   * @return Promise<void>
   */
  saveCameraConfig(config: CameraConfig): Promise<void>;

  /**
   * @brief 获取保存的相机配置
   *
   * @return Promise<CameraConfig | null> 保存的配置，如果不存在返回 null
   */
  getCameraConfig(): Promise<CameraConfig | null>;

  // ==========================================================================
  // 数据管理
  // ==========================================================================

  /**
   * @brief 清除所有持久化数据
   *
   * 【用途】
   * - 用户重置设置时
   * - 退出登录时
   *
   * @return Promise<void>
   */
  clearAll(): Promise<void>;

  /**
   * @brief 检查是否有持久化数据
   *
   * @return Promise<boolean> 是否有数据
   */
  hasData(): Promise<boolean>;

  // ==========================================================================
  // 资源管理
  // ==========================================================================

  /**
   * @brief 释放资源
   *
   * @return Promise<void>
   */
  release(): Promise<void>;
}
