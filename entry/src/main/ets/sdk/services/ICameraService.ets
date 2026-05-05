/**
 * ============================================================================
 * ICameraService.ets - 相机服务接口
 * ============================================================================
 *
 * 【文件说明】
 * 定义相机服务的核心接口
 * 这是服务层的抽象，位于依赖层次的最高层
 *
 * 【设计原则应用】
 * 1. 【依赖倒置原则 DIP】
 *    - 高层模块依赖这个抽象接口
 *    - 不依赖具体的相机服务实现
 *
 * 2. 【接口隔离原则 ISP】
 *    - 只定义相机服务的必要方法
 *    - 不包含无关的功能
 *
 * 3. 【单一职责原则 SRP】
 *    - 只负责定义相机服务的契约
 *    - 不包含实现逻辑
 *
 * 【新人学习笔记】
 * - "接口"：定义行为契约
 * - "实现"：具体的行为
 * - "多态"：同一接口，不同实现
 *
 * 【实现示例】
 * - CameraService: 基本的相机服务实现
 * - NetworkCameraService: 网络相机服务实现（二期）
 *
 * 【Android类比】
 * 类似于 CameraX 的 CameraProvider 或自定义相机服务接口
 *
 * ============================================================================
 */

import { CameraConfig } from '../../data/models/CameraConfig';
import { ICameraEventListener } from '../camera/CameraExports';

/**
 * @brief 相机服务接口
 *
 * 【设计原则：接口隔离原则 ISP】
 * - 定义相机服务的最小接口集
 * - 客户端不依赖它不使用的方法
 *
 * 【职责】
 * - 管理相机的生命周期
 * - 控制预览的启动和停止
 * - 提供状态查询
 * - 管理事件监听
 */
export interface ICameraService {
  // ==========================================================================
  // 生命周期管理
  // ==========================================================================

  /**
   * @brief 初始化相机
   *
   * 【操作说明】
   * - 创建相机数据源
   * - 配置预览表面
   * - 准备相机资源
   *
   * @param surfaceId XComponent 的 surfaceId
   * @return Promise<boolean> 是否成功
   */
  initialize(surfaceId: string): Promise<boolean>;

  /**
   * @brief 释放资源
   *
   * @return Promise<void>
   */
  release(): Promise<void>;

  // ==========================================================================
  // 预览控制
  // ==========================================================================

  /**
   * @brief 启动预览
   *
   * @param config 相机配置
   * @return Promise<boolean> 是否成功
   */
  startPreview(config: CameraConfig): Promise<boolean>;

  /**
   * @brief 停止预览
   *
   * @return Promise<void>
   */
  stopPreview(): Promise<void>;

  // ==========================================================================
  // 状态查询
  // ==========================================================================

  /**
   * @brief 是否正在预览
   *
   * @return 是否正在预览
   */
  isPreviewing(): boolean;

  /**
   * @brief 获取当前配置
   *
   * @return 当前配置，如果未设置返回 null
   */
  getCurrentConfig(): CameraConfig | null;

  // ==========================================================================
  // 事件监听
  // ==========================================================================

  /**
   * @brief 添加事件监听器
   *
   * @param listener 监听器
   */
  addEventListener(listener: ICameraEventListener): void;

  /**
   * @brief 移除事件监听器
   *
   * @param listener 监听器
   */
  removeEventListener(listener: ICameraEventListener): void;
}
