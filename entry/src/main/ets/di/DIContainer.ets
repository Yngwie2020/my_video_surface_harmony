/**
 * ============================================================================
 * DIContainer.ets - 依赖注入容器
 * ============================================================================
 *
 * 【文件说明】
 * 本文件负责组装和配置整个应用的所有依赖
 * 这是唯一可以跨层访问所有模块的地方
 *
 * 【设计原则：依赖注入容器】
 * - 集中管理所有对象的创建和依赖关系
 * - 遵循依赖倒置原则：高层模块通过接口依赖低层模块
 * - 避免各层之间的跨层直接依赖
 *
 * 【架构层次】
 * 这个模块位于"应用层"或"组装层"，可以访问所有层：
 * - UI层 (pages)
 * - ViewModel层 (viewmodel)
 * - 业务层 (business)
 * - 服务层 (sdk)
 * - 数据层 (data)
 *
 * 【分层依赖规则】
 * 其他层必须遵守的依赖规则：
 * - UI层 → 只能依赖 ViewModel层
 * - ViewModel层 → 只能依赖 业务层
 * - 业务层 → 只能依赖 服务层、数据层
 * - 服务层 → 只能依赖 数据层、相机数据源
 *
 * 【新人学习笔记】
 * - "依赖注入容器"：负责创建和管理所有依赖
 * - "组装"：将各个组件组合成一个完整的应用
 * - "单一职责"：这个容器只负责依赖注入，不包含业务逻辑
 *
 * 【Android类比】
 * 类似于 Android 的 Dagger 模块或 Hilt 容器
 *
 * ============================================================================
 */

import { common } from '@kit.AbilityKit';

import { CameraViewModel } from '../viewmodel/CameraViewModel';
import { CameraManager, createCameraManager } from '../business/managers/CameraManager';
import { CameraService, createCameraService } from '../sdk/CameraService';
import { ICameraService } from '../sdk/services/ICameraService';
import { ICameraSourceFactory } from '../sdk/camera/CameraExports';
import { createPhoneCameraSourceFactory } from '../sdk/camera/PhoneCameraSource';
import { ICameraConfigRepository, createCameraConfigRepository } from '../data/repositories/RepositoriesExports';

// ============================================================================
// 应用容器
// ============================================================================

/**
 * @brief 应用依赖注入容器
 *
 * 【设计模式：服务定位器模式 + 工厂模式】
 * - 集中管理所有依赖的创建
 * - 提供类型安全的依赖获取方法
 * - 单例模式：整个应用只有一个容器实例
 *
 * 【设计原则】
 * - 单一职责：只负责依赖注入
 * - 依赖倒置：返回接口类型
 * - 开放封闭：可扩展新的依赖配置
 *
 * 【新人学习笔记】
 * - "容器"：管理对象的生命周期和依赖关系
 * - "单例"：全局只有一个实例
 * - "惰性初始化"：首次使用时才创建
 *
 * 【Android类比】
 * 类似于 Dagger 的 @Component 或 Hilt 的入口点
 */
export class DIContainer {
  // ==========================================================================
  // 私有成员变量
  // ==========================================================================

  /**
   * 应用上下文
   */
  private context: common.UIAbilityContext | null = null;

  /**
   * 相机数据源工厂（单例）
   */
  private cameraFactory: ICameraSourceFactory | null = null;

  /**
   * 相机服务（单例）
   */
  private cameraService: CameraService | null = null;

  /**
   * 相机管理器（单例）
   */
  private cameraManager: CameraManager | null = null;

  /**
   * 相机ViewModel（单例）
   */
  private cameraViewModel: CameraViewModel | null = null;

  /**
   * 相机配置仓库（单例）
   */
  private cameraConfigRepository: ICameraConfigRepository | null = null;

  /**
   * 日志标签
   */
  private readonly TAG: string = 'DIContainer';

  // ==========================================================================
  // 单例模式
  // ==========================================================================

  /**
   * 单例实例
   */
  private static instance: DIContainer | null = null;

  /**
   * @brief 获取容器单例
   *
   * @param context 应用上下文（首次调用时必须提供）
   * @return 容器实例
   */
  static getInstance(context?: common.UIAbilityContext): DIContainer {
    if (!DIContainer.instance) {
      DIContainer.instance = new DIContainer(context);
    } else if (context && !DIContainer.instance.context) {
      // 如果首次创建时没有 context，后续可以设置
      DIContainer.instance.context = context;
    }
    return DIContainer.instance;
  }

  /**
   * @brief 私有构造函数
   *
   * @param context 应用上下文
   */
  private constructor(context?: common.UIAbilityContext) {
    this.context = context || null;
    this.log('DIContainer created');
  }

  /**
   * @brief 设置应用上下文
   *
   * 【说明】
   * - 如果初始化时没有 context，可以通过此方法设置
   * - 必须在获取需要 context 的依赖之前调用
   *
   * @param context 应用上下文
   */
  setContext(context: common.UIAbilityContext): void {
    this.context = context;
    this.log('Context set');
  }

  // ==========================================================================
  // 依赖获取方法
  // ==========================================================================

  /**
   * @brief 获取或创建相机数据源工厂
   *
   * 【设计原则：工厂模式】
   * - 返回接口类型，不暴露具体实现
   * - 一期：PhoneCameraSourceFactory（手机摄像头）
   * - 二期：NetworkCameraSourceFactory（网络相机）
   *
   * @return 相机数据源工厂
   */
  getCameraFactory(): ICameraSourceFactory {
    if (!this.cameraFactory) {
      // 一期：使用手机摄像头
      this.cameraFactory = createPhoneCameraSourceFactory();
      this.log('CameraFactory created: PhoneCameraSourceFactory');

      // 二期扩展：切换到网络相机
      // this.cameraFactory = createNetworkCameraSourceFactory('192.168.1.100', 8080);
      // this.log('CameraFactory created: NetworkCameraSourceFactory');
    }
    return this.cameraFactory;
  }

  /**
   * @brief 获取或创建相机服务
   *
   * 【依赖注入】
   * - 自动注入相机工厂
   * - 返回单例实例
   *
   * @return 相机服务
   */
  getCameraService(): CameraService {
    if (!this.cameraService) {
      const factory = this.getCameraFactory();
      this.cameraService = createCameraService(factory);
      this.log('CameraService created');
    }
    return this.cameraService;
  }

  /**
   * @brief 获取或创建相机管理器
   *
   * 【依赖注入】
   * - 自动注入相机服务
   * - 返回单例实例
   *
   * @return 相机管理器
   */
  getCameraManager(): CameraManager {
    if (!this.cameraManager) {
      const service = this.getCameraService();
      this.cameraManager = createCameraManager(service);
      this.log('CameraManager created');
    }
    return this.cameraManager;
  }

  /**
   * @brief 获取或创建相机ViewModel
   *
   * 【依赖注入】
   * - 自动注入相机管理器
   * - 返回单例实例
   * - UI层通过此方法获取ViewModel
   *
   * @return 相机ViewModel
   */
  getCameraViewModel(): CameraViewModel {
    if (!this.cameraViewModel) {
      const manager = this.getCameraManager();
      this.cameraViewModel = new CameraViewModel(manager);
      this.log('CameraViewModel created');
    }
    return this.cameraViewModel;
  }

  /**
   * @brief 获取或创建相机配置仓库
   *
   * 【依赖注入】
   * - 需要 UIAbilityContext 才能创建
   * - 返回单例实例
   * - 用于持久化用户偏好设置
   *
   * @return 相机配置仓库
   * @throws 如果 context 未设置则抛出错误
   */
  getCameraConfigRepository(): ICameraConfigRepository {
    if (!this.cameraConfigRepository) {
      if (!this.context) {
        throw new Error('[DIContainer] Context not set, cannot create CameraConfigRepository');
      }
      this.cameraConfigRepository = createCameraConfigRepository(this.context);
      this.log('CameraConfigRepository created');
    }
    return this.cameraConfigRepository;
  }

  // ==========================================================================
  // 生命周期管理
  // ==========================================================================

  /**
   * @brief 清理所有资源
   *
   * 【调用时机】
   * - 应用退出时
   * - 内存不足时
   *
   * @return Promise<void>
   */
  async cleanup(): Promise<void> {
    this.log('cleanup called');

    // 清理 ViewModel
    if (this.cameraViewModel) {
      await this.cameraViewModel.onCleared();
      this.cameraViewModel = null;
    }

    // 清理配置仓库
    if (this.cameraConfigRepository) {
      await this.cameraConfigRepository.release();
      this.cameraConfigRepository = null;
    }

    // 清理其他单例
    this.cameraManager = null;
    this.cameraService = null;
    this.cameraFactory = null;

    this.log('cleanup completed');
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
}

// ============================================================================
// 便捷函数 - 简化UI层的调用
// ============================================================================

/**
 * @brief 获取相机ViewModel（便捷函数）
 *
 * 【设计原则：门面模式】
 * - 为UI层提供简单的访问接口
 * - 隐藏容器的复杂性
 *
 * 【使用示例】
 * ```typescript
 * import { getCameraViewModel } from '../di/DIContainer';
 *
 * private viewModel: CameraViewModel = getCameraViewModel();
 * ```
 *
 * @return 相机ViewModel
 */
export function getCameraViewModel(): CameraViewModel {
  return DIContainer.getInstance().getCameraViewModel();
}

/**
 * @brief 清理应用资源（便捷函数）
 *
 * @return Promise<void>
 */
export function cleanupApp(): Promise<void> {
  return DIContainer.getInstance().cleanup();
}
