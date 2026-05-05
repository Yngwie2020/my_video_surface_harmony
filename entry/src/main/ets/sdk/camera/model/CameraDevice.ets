/**
 * ============================================================================
 * CameraDevice.ets - 相机设备信息定义
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义相机设备的元数据
 *
 * 【设计原则】
 * - 单一职责：只负责设备信息定义
 * - 数据类模式：只包含数据，不包含逻辑
 *
 * ============================================================================
 */

// ============================================================================
// 相机位置枚举
// ============================================================================

/**
 * @brief 相机位置
 *
 * 【新人学习笔记】
 * - 定义相机的物理位置
 * - 用于选择前置或后置摄像头
 */
export enum CameraPosition {
  /** 前置摄像头 */
  FRONT = 'front',

  /** 后置摄像头 */
  BACK = 'back',

  /** 外接相机 */
  EXTERNAL = 'external'
}

/**
 * @brief 获取相机位置的显示名称
 */
export function getCameraPositionName(position: CameraPosition): string {
  const names: Record<CameraPosition, string> = {
    [CameraPosition.FRONT]: '前置',
    [CameraPosition.BACK]: '后置',
    [CameraPosition.EXTERNAL]: '外接'
  };
  return names[position] || '未知';
}

// ============================================================================
// 相机类型枚举
// ============================================================================

/**
 * @brief 相机类型
 *
 * 【新人学习笔记】
 * - 定义相机的连接类型
 * - 区分内置和外接相机
 */
export enum CameraType {
  /** 内置相机 */
  BUILT_IN = 'built_in',

  /** USB 相机 */
  USB = 'usb',

  /** 网络相机 */
  NETWORK = 'network'
}

/**
 * @brief 获取相机类型的显示名称
 */
export function getCameraTypeName(type: CameraType): string {
  const names: Record<CameraType, string> = {
    [CameraType.BUILT_IN]: '内置',
    [CameraType.USB]: 'USB',
    [CameraType.NETWORK]: '网络'
  };
  return names[type] || '未知';
}

// ============================================================================
// 相机设备信息接口
// ============================================================================

/**
 * @brief 相机设备信息
 *
 * 【设计原则】
 * - 封装相机的元数据
 * - 便于显示和选择相机
 * - 不可变数据对象
 *
 * 【新人学习笔记】
 * - 使用 readonly 修饰符确保不可变性
 * - 接口定义数据结构，类实现具体逻辑
 */
export interface ICameraDevice {
  /** 相机ID */
  cameraId: string;

  /** 相机名称 */
  cameraName: string;

  /** 相机位置 */
  cameraPosition: CameraPosition;

  /** 相机类型 */
  cameraType: CameraType;
}

/**
 * @brief 相机设备信息实现
 *
 * 【设计模式】数据类模式 (Data Class Pattern)
 * - 提供便捷的创建方法
 * - 提供 equals/hashCode 方法
 */
export class CameraDevice implements ICameraDevice {
  readonly cameraId: string;
  readonly cameraName: string;
  readonly cameraPosition: CameraPosition;
  readonly cameraType: CameraType;

  constructor(
    cameraId: string,
    cameraName: string,
    cameraPosition: CameraPosition,
    cameraType: CameraType
  ) {
    this.cameraId = cameraId;
    this.cameraName = cameraName;
    this.cameraPosition = cameraPosition;
    this.cameraType = cameraType;
  }

  /**
   * @brief 创建后置相机设备
   */
  static createBackCamera(cameraId: string, cameraName: string = '后置相机'): CameraDevice {
    return new CameraDevice(
      cameraId,
      cameraName,
      CameraPosition.BACK,
      CameraType.BUILT_IN
    );
  }

  /**
   * @brief 创建前置相机设备
   */
  static createFrontCamera(cameraId: string, cameraName: string = '前置相机'): CameraDevice {
    return new CameraDevice(
      cameraId,
      cameraName,
      CameraPosition.FRONT,
      CameraType.BUILT_IN
    );
  }

  /**
   * @brief 是否为后置相机
   */
  isBackCamera(): boolean {
    return this.cameraPosition === CameraPosition.BACK;
  }

  /**
   * @brief 是否为前置相机
   */
  isFrontCamera(): boolean {
    return this.cameraPosition === CameraPosition.FRONT;
  }

  /**
   * @brief 是否为内置相机
   */
  isBuiltIn(): boolean {
    return this.cameraType === CameraType.BUILT_IN;
  }

  /**
   * @brief 转换为字符串描述
   */
  toString(): string {
    return `CameraDevice[id=${this.cameraId}, name=${this.cameraName}, pos=${this.cameraPosition}, type=${this.cameraType}]`;
  }

  /**
   * @brief 判断两个设备是否相同
   */
  equals(other: ICameraDevice): boolean {
    return this.cameraId === other.cameraId;
  }
}
