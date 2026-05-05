/**
 * ============================================================================
 * CameraConfigRepository.ets - 相机配置仓库实现
 * ============================================================================
 *
 * 【文件说明】
 * 使用 HarmonyOS Preferences API 实现相机配置的持久化
 *
 * 【设计原则应用】
 * 1. 【单一职责原则 SRP】
 *    - 只负责配置的持久化
 *    - 不包含业务逻辑
 *
 * 2. 【依赖倒置原则 DIP】
 *    - 实现 ICameraConfigRepository 接口
 *    - 依赖抽象而非具体实现
 *
 * 【技术实现】
 * - 使用 @ohos.data.preferences 进行键值对存储
 * - 数据存储在应用的私有目录
 * - 线程安全：Preferences API 保证线程安全
 *
 * 【新人学习笔记】
 * - "Preferences"：轻量级键值对存储
 * - "Context"：应用上下文，用于访问系统资源
 * - "异步操作"：使用 Promise 避免阻塞主线程
 *
 * 【Android类比】
 * 类似于 Android 的 SharedPreferences 或 Jetpack DataStore
 *
 * ============================================================================
 */

import { preferences } from '@kit.ArkData';
import { BusinessError } from '@kit.BasicServicesKit';
import { common } from '@kit.AbilityKit';

import { ICameraConfigRepository, UserPreferences } from './ICameraConfigRepository';
import { CameraConfig } from '../models/CameraConfig';

// ============================================================================
// 存储键名常量
// ============================================================================

/**
 * @brief Preferences 存储键名
 *
 * 【设计原则】
 * - 使用常量避免魔法字符串
 * - 统一管理键名，便于维护
 */
class StorageKeys {
  /** Preferences 文件名 */
  static readonly STORE_NAME: string = 'camera_config_store';

  // 用户偏好设置键名
  static readonly KEY_PREFERRED_POSITION: string = 'preferred_camera_position';
  static readonly KEY_DEFAULT_RESOLUTION: string = 'default_resolution_preset';
  static readonly KEY_DEFAULT_FPS: string = 'default_fps';
  static readonly KEY_HARDWARE_ACCELERATION: string = 'hardware_acceleration';
  static readonly KEY_BUFFER_COUNT: string = 'buffer_count';

  // 相机配置键名
  static readonly KEY_CAMERA_CONFIG: string = 'camera_config_json';
}

// ============================================================================
// 默认值常量
// ============================================================================

/**
 * @brief 默认偏好设置
 */
const DEFAULT_PREFERENCES: UserPreferences = {
  preferredCameraPosition: 'back',
  defaultResolutionPreset: 'hd',
  defaultFps: 30,
  enableHardwareAcceleration: true,
  bufferCount: 3
};

// ============================================================================
// 相机配置仓库实现
// ============================================================================

/**
 * @brief 相机配置仓库实现
 *
 * 【设计模式】仓储模式的具体实现
 * - 使用 Preferences API 实现数据持久化
 * - 提供类型安全的数据访问接口
 *
 * 【线程安全】
 * - Preferences API 保证线程安全
 * - 所有操作都是异步的
 *
 * 【数据位置】
 * - 数据存储在应用的私有目录
 * - 路径：/data/data/{package}/preferences/
 */
export class CameraConfigRepository implements ICameraConfigRepository {
  /** Preferences 存储实例 */
  private preferencesStore: preferences.Preferences | null = null;

  /** Context 上下文 */
  private context: common.UIAbilityContext;

  /** 初始化状态 */
  private isInitialized: boolean = false;

  /**
   * @brief 构造函数
   *
   * @param context 应用上下文
   */
  constructor(context: common.UIAbilityContext) {
    this.context = context;
  }

  // ==========================================================================
  // 初始化
  // ==========================================================================

  /**
   * @brief 初始化仓库
   *
   * 【说明】
   * - 首次访问数据前必须调用
   * - 可以多次调用，保证幂等性
   *
   * @return Promise<void>
   */
  async initialize(): Promise<void> {
    if (this.isInitialized) {
      return;
    }

    try {
      // 获取 Preferences 存储实例
      this.preferencesStore = await preferences.getPreferences(this.context, StorageKeys.STORE_NAME);
      this.isInitialized = true;
    } catch (error) {
      const err = error as BusinessError;
      console.error(`[CameraConfigRepository] Initialize failed: code=${err.code}, message=${err.message}`);
      throw new Error(`[CameraConfigRepository] Initialize failed: ${err.message}`);
    }
  }

  /**
   * @brief 确保已初始化
   *
   * @private
   */
  private async ensureInitialized(): Promise<void> {
    if (!this.isInitialized) {
      await this.initialize();
    }
  }

  // ==========================================================================
  // 用户偏好设置
  // ==========================================================================

  /**
   * @brief 保存用户偏好设置
   *
   * @param preferences 用户偏好设置
   */
  async saveUserPreferences(preferences: UserPreferences): Promise<void> {
    await this.ensureInitialized();

    if (!this.preferencesStore) {
      throw new Error('[CameraConfigRepository] Preferences store not initialized');
    }

    try {
      await this.preferencesStore.put(StorageKeys.KEY_PREFERRED_POSITION, preferences.preferredCameraPosition);
      await this.preferencesStore.put(StorageKeys.KEY_DEFAULT_RESOLUTION, preferences.defaultResolutionPreset);
      await this.preferencesStore.put(StorageKeys.KEY_DEFAULT_FPS, preferences.defaultFps);
      await this.preferencesStore.put(StorageKeys.KEY_HARDWARE_ACCELERATION, preferences.enableHardwareAcceleration);
      await this.preferencesStore.put(StorageKeys.KEY_BUFFER_COUNT, preferences.bufferCount);

      // 刷新到磁盘
      await this.preferencesStore.flush();

      console.info('[CameraConfigRepository] User preferences saved successfully');
    } catch (error) {
      const err = error as BusinessError;
      console.error(`[CameraConfigRepository] Save user preferences failed: code=${err.code}, message=${err.message}`);
      throw new Error(`[CameraConfigRepository] Operation failed: ${err.message}`);
    }
  }

  /**
   * @brief 获取用户偏好设置
   *
   * @return Promise<UserPreferences> 用户偏好设置
   */
  async getUserPreferences(): Promise<UserPreferences> {
    await this.ensureInitialized();

    if (!this.preferencesStore) {
      throw new Error('[CameraConfigRepository] Preferences store not initialized');
    }

    try {
      const position = await this.preferencesStore.get(
        StorageKeys.KEY_PREFERRED_POSITION,
        DEFAULT_PREFERENCES.preferredCameraPosition
      ) as 'back' | 'front' | 'external';

      const resolution = await this.preferencesStore.get(
        StorageKeys.KEY_DEFAULT_RESOLUTION,
        DEFAULT_PREFERENCES.defaultResolutionPreset
      ) as string;

      const fps = await this.preferencesStore.get(
        StorageKeys.KEY_DEFAULT_FPS,
        DEFAULT_PREFERENCES.defaultFps
      ) as number;

      const hardwareAccel = await this.preferencesStore.get(
        StorageKeys.KEY_HARDWARE_ACCELERATION,
        DEFAULT_PREFERENCES.enableHardwareAcceleration
      ) as boolean;

      const bufferCount = await this.preferencesStore.get(
        StorageKeys.KEY_BUFFER_COUNT,
        DEFAULT_PREFERENCES.bufferCount
      ) as number;

      return {
        preferredCameraPosition: position,
        defaultResolutionPreset: resolution,
        defaultFps: fps,
        enableHardwareAcceleration: hardwareAccel,
        bufferCount: bufferCount
      };
    } catch (error) {
      const err = error as BusinessError;
      console.error(`[CameraConfigRepository] Get user preferences failed: code=${err.code}, message=${err.message}`);
      return DEFAULT_PREFERENCES;
    }
  }

  // ==========================================================================
  // 相机配置
  // ==========================================================================

  /**
   * @brief 保存相机配置
   *
   * @param config 相机配置
   */
  async saveCameraConfig(config: CameraConfig): Promise<void> {
    await this.ensureInitialized();

    if (!this.preferencesStore) {
      throw new Error('[CameraConfigRepository] Preferences store not initialized');
    }

    try {
      // 将配置序列化为 JSON 字符串
      const json = config.toJson();
      await this.preferencesStore.put(StorageKeys.KEY_CAMERA_CONFIG, json);
      await this.preferencesStore.flush();

      console.info('[CameraConfigRepository] Camera config saved successfully');
    } catch (error) {
      const err = error as BusinessError;
      console.error(`[CameraConfigRepository] Save camera config failed: code=${err.code}, message=${err.message}`);
      throw new Error(`[CameraConfigRepository] Operation failed: ${err.message}`);
    }
  }

  /**
   * @brief 获取保存的相机配置
   *
   * @return Promise<CameraConfig | null> 保存的配置，如果不存在返回 null
   */
  async getCameraConfig(): Promise<CameraConfig | null> {
    await this.ensureInitialized();

    if (!this.preferencesStore) {
      throw new Error('[CameraConfigRepository] Preferences store not initialized');
    }

    try {
      const json = await this.preferencesStore.get(StorageKeys.KEY_CAMERA_CONFIG, '') as string;

      if (!json || json.length === 0) {
        return null;
      }

      // 从 JSON 反序列化
      const config = CameraConfig.fromJson(json);

      // 验证配置有效性
      if (!config.isValid()) {
        console.warn('[CameraConfigRepository] Invalid camera config loaded, returning null');
        return null;
      }

      return config;
    } catch (error) {
      const err = error as BusinessError;
      console.error(`[CameraConfigRepository] Get camera config failed: code=${err.code}, message=${err.message}`);
      return null;
    }
  }

  // ==========================================================================
  // 数据管理
  // ==========================================================================

  /**
   * @brief 清除所有持久化数据
   */
  async clearAll(): Promise<void> {
    await this.ensureInitialized();

    if (!this.preferencesStore) {
      throw new Error('[CameraConfigRepository] Preferences store not initialized');
    }

    try {
      // 删除所有键
      await this.preferencesStore.delete(StorageKeys.KEY_PREFERRED_POSITION);
      await this.preferencesStore.delete(StorageKeys.KEY_DEFAULT_RESOLUTION);
      await this.preferencesStore.delete(StorageKeys.KEY_DEFAULT_FPS);
      await this.preferencesStore.delete(StorageKeys.KEY_HARDWARE_ACCELERATION);
      await this.preferencesStore.delete(StorageKeys.KEY_BUFFER_COUNT);
      await this.preferencesStore.delete(StorageKeys.KEY_CAMERA_CONFIG);

      await this.preferencesStore.flush();

      console.info('[CameraConfigRepository] All data cleared successfully');
    } catch (error) {
      const err = error as BusinessError;
      console.error(`[CameraConfigRepository] Clear data failed: code=${err.code}, message=${err.message}`);
      throw new Error(`[CameraConfigRepository] Operation failed: ${err.message}`);
    }
  }

  /**
   * @brief 检查是否有持久化数据
   *
   * @return Promise<boolean> 是否有数据
   */
  async hasData(): Promise<boolean> {
    await this.ensureInitialized();

    if (!this.preferencesStore) {
      return false;
    }

    try {
      const json = await this.preferencesStore.get(StorageKeys.KEY_CAMERA_CONFIG, '') as string;
      return !!json && json.length > 0;
    } catch (error) {
      const err = error as BusinessError;
      console.error(`[CameraConfigRepository] Check data failed: code=${err.code}, message=${err.message}`);
      return false;
    }
  }

  // ==========================================================================
  // 资源释放
  // ==========================================================================

  /**
   * @brief 释放资源
   *
   * 【调用时机】
   * - 应用退出时
   * - 不再需要持久化功能时
   */
  async release(): Promise<void> {
    if (this.preferencesStore) {
      try {
        // 不再需要 Preferences 实例时，可以调用 deletePreferences
        // 注意：这会删除 Preferences 文件，谨慎使用
        // await preferences.deletePreferences(this.context, StorageKeys.STORE_NAME);
        this.preferencesStore = null;
        this.isInitialized = false;
        console.info('[CameraConfigRepository] Resources released');
      } catch (error) {
        const err = error as BusinessError;
        console.error(`[CameraConfigRepository] Release failed: code=${err.code}, message=${err.message}`);
      }
    }
  }
}

// ============================================================================
// 工厂函数
// ============================================================================

/**
 * @brief 创建相机配置仓库
 *
 * @param context 应用上下文
 * @return 相机配置仓库实例
 */
export function createCameraConfigRepository(context: common.UIAbilityContext): CameraConfigRepository {
  return new CameraConfigRepository(context);
}
