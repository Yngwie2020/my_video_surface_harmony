/**
 * ============================================================================
 * CameraExports.ets - 相机模块聚合导出
 * ============================================================================
 *
 * 【文件说明】
 * 本文件是相机模块的统一导出入口
 * 重新导出所有子模块的类型，提供便捷的访问方式
 *
 * 【设计原则】
 * - 向后兼容：保持原有的 import 语句可用
 * - 单一入口：提供一个地方导入所有相机相关类型
 *
 * 【依赖层次】
 * 此文件位于依赖层次的最高层，聚合导出所有子模块
 *
 * 【使用方式】
 * ```typescript
 * // 方式1：从聚合文件导入所有类型
 * import { ICameraSource, CameraState, CameraError } from './CameraExports';
 *
 * // 方式2：从具体文件导入（更明确）
 * import { ICameraSource } from './core/ICameraSource';
 * import { CameraState } from './model/CameraState';
 * ```
 *
 * ============================================================================
 */

// ============================================================================
// 导出基础类型
// ============================================================================

export type { FrameCallback } from './types/CameraTypes';

// ============================================================================
// 导出模型层
// ============================================================================

export { CameraState, StateTransition } from './model/CameraState';
export { CameraError, CameraErrorType } from './model/CameraError';
export {
  CameraEventType,
  ICameraEventListener,
  CameraEventData,
  CameraEvent
} from './model/CameraEvent';
export {
  CameraPosition,
  CameraType,
  ICameraDevice,
  CameraDevice,
  getCameraPositionName,
  getCameraTypeName
} from './model/CameraDevice';

// ============================================================================
// 导出核心层
// ============================================================================

export type { ICameraSource } from './core/ICameraSource';
export type {
  ICameraSourceFactory,
  ICameraSourceFactoryConfig,
  FactoryContext
} from './core/ICameraSourceFactory';
