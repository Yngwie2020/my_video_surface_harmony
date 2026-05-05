/**
 * ============================================================================
 * CameraConfig.ets - 相机配置数据模型
 * ============================================================================
 *
 * 【文件说明】
 * 本文件定义了相机相关的配置数据模型
 *
 * 【设计原则应用】
 * 1. 【单一职责原则 SRP】
 *    - 只负责配置数据的存储和验证
 *    - 不包含业务逻辑
 *
 * 2. 【共同封闭原则 CCP】
 *    - 配置相关的变化被封闭在这个类中
 *    - 修改配置时只需要修改这个类
 *
 * 3. 【接口隔离原则 ISP】
 *    - 只暴露必要的属性
 *    - 不包含无关的配置项
 *
 * 【新人学习笔记】
 * - "数据模型"：用于存储数据的类
 * - "类"：属性和方法的集合
 * - "接口"：定义类必须实现的方法
 *
 * 【Android类比】
 * 类似于Android的Camera.Parameters或Configuration类
 *
 * ============================================================================
 */

/**
 * @brief 像素格式枚举
 *
 * 【新人学习笔记】
 * - "枚举"：给数字起有意义的名字
 * - 使用枚举可以提高代码可读性
 * - 例如：PixelFormat.RGBA_8888 比数字 5 更容易理解
 *
 * 【Android类比】
 * 对应Android的PixelFormat和ImageFormat常量
 */
export enum PixelFormat {
  /**
   * RGB 565 - 16位色深
   * 每个像素2字节
   * 适用于：低性能设备
   */
  RGB_565 = 1,

  /**
   * RGBA 8888 - 32位色深（最常用）
   * 每个像素4字节：R(8位) + G(8位) + B(8位) + A(8位)
   * 适用于：大多数应用场景
   */
  RGBA_8888 = 5,

  /**
   * RGBX 8888 - 32位色深，忽略Alpha
   * 每个像素4字节
   */
  RGBX_8888 = 4,

  /**
   * BGRA 8888 - 32位色深，字节顺序相反
   */
  BGRA_8888 = 6,

  /**
   * YUV 420 SP - NV12格式
   * Y平面完整，UV平面交错
   * 适用于：视频编码
   */
  YUV_420_SP = 2,

  /**
   * YUV 420 P - I420格式
   * Y、U、V平面分别存储
   */
  YUV_420_P = 3
}

/**
 * @brief 预设分辨率枚举
 *
 * 【设计原则：无环依赖原则 ADP】
 * 使用枚举代替魔法数字，提高代码可读性
 */
export enum ResolutionPreset {
  /** VGA (640x480) */
  VGA = 'vga',
  /** HD (1280x720) */
  HD = 'hd',
  /** Full HD (1920x1080) */
  FULL_HD = 'full_hd',
  /** 4K (3840x2160) */
  UHD_4K = 'uhd_4k'
}

/**
 * @brief C++层格式的配置接口
 *
 * 【新人学习笔记】
 * - ArkTS要求对象字面量必须对应显式声明的类或接口
 * - 这里定义接口来满足这个要求
 */
export interface NativeConfig {
  width: number;
  height: number;
  fps: number;
  format: number;
}

/**
 * @brief JSON配置对象接口
 *
 * 【新人学习笔记】
 * - 为JSON解析结果定义类型
 * - 避免使用any类型
 */
export interface JsonConfigObject {
  width?: number;
  height?: number;
  fps?: number;
  format?: number;
  useHardwareAcceleration?: boolean;
  bufferCount?: number;
}

/**
 * @brief 相机视频配置
 *
 * 【设计模式】建造者模式 (Builder Pattern)
 * - 提供链式调用构建配置
 * - 提供预设配置快速创建
 *
 * 【新人学习笔记】
 * - "类"：属性和方法的集合
 * - "构造函数"：创建对象时调用的方法
 * - "静态方法"：不需要创建对象就可以调用
 *
 * 【Android类比】
 * 类似于Java的Record或Kotlin的Data Class
 */
export class CameraConfig {
  // ==========================================================================
  // 公共属性
  // ==========================================================================

  /**
   * 视频宽度（像素）
   */
  width: number;

  /**
   * 视频高度（像素）
   */
  height: number;

  /**
   * 目标帧率（FPS）
   */
  fps: number;

  /**
   * 像素格式
   */
  format: PixelFormat;

  /**
   * 是否使用硬件加速
   */
  useHardwareAcceleration: boolean;

  /**
   * 缓冲区队列大小
   */
  bufferCount: number;

  // ==========================================================================
  // 构造函数
  // ==========================================================================

  /**
   * @brief 构造函数
   */
  constructor(
    width: number = 640,
    height: number = 480,
    fps: number = 30,
    format: PixelFormat = PixelFormat.RGBA_8888
  ) {
    this.width = width;
    this.height = height;
    this.fps = fps;
    this.format = format;
    this.useHardwareAcceleration = true;
    this.bufferCount = 3;
  }

  // ==========================================================================
  // 静态工厂方法 - 预设配置
  // ==========================================================================

  /**
   * @brief 创建VGA配置
   */
  static vga(): CameraConfig {
    return new CameraConfig(640, 480, 30, PixelFormat.RGBA_8888);
  }

  /**
   * @brief 创建HD配置
   */
  static hd(): CameraConfig {
    return new CameraConfig(1280, 720, 30, PixelFormat.RGBA_8888);
  }

  /**
   * @brief 创建全高清配置
   */
  static fullHd(): CameraConfig {
    return new CameraConfig(1920, 1080, 30, PixelFormat.RGBA_8888);
  }

  /**
   * @brief 创建高帧率配置
   */
  static highFps(): CameraConfig {
    return new CameraConfig(1280, 720, 60, PixelFormat.RGBA_8888);
  }

  /**
   * @brief 根据预设枚举创建配置
   */
  static fromPreset(preset: ResolutionPreset): CameraConfig {
    switch (preset) {
      case ResolutionPreset.VGA:
        return CameraConfig.vga();
      case ResolutionPreset.HD:
        return CameraConfig.hd();
      case ResolutionPreset.FULL_HD:
        return CameraConfig.fullHd();
      case ResolutionPreset.UHD_4K:
        return new CameraConfig(3840, 2160, 30, PixelFormat.RGBA_8888);
      default:
        return CameraConfig.vga();
    }
  }

  // ==========================================================================
  // 验证方法
  // ==========================================================================

  /**
   * @brief 验证配置是否有效
   */
  isValid(): boolean {
    return this.width > 0 &&
      this.height > 0 &&
      this.fps > 0 &&
      this.fps <= 120 &&
      this.bufferCount > 0;
  }

  /**
   * @brief 获取每帧数据大小（字节）
   */
  getFrameSize(): number {
    switch (this.format) {
      case PixelFormat.RGB_565:
        return this.width * this.height * 2;
      case PixelFormat.RGBA_8888:
      case PixelFormat.RGBX_8888:
      case PixelFormat.BGRA_8888:
        return this.width * this.height * 4;
      case PixelFormat.YUV_420_SP:
      case PixelFormat.YUV_420_P:
        return this.width * this.height * 3 / 2;
      default:
        return this.width * this.height * 4;
    }
  }

  // ==========================================================================
  // 转换方法
  // ==========================================================================

  /**
   * @brief 转换为C++层需要的对象格式
   */
  toNativeConfig(): NativeConfig {
    // 【ArkTS限制】必须创建显式类型的对象
    const config: NativeConfig = {
      width: this.width,
      height: this.height,
      fps: this.fps,
      format: this.format
    };
    return config;
  }

  /**
   * @brief 转换为JSON字符串
   */
  toJson(): string {
    return JSON.stringify({
      width: this.width,
      height: this.height,
      fps: this.fps,
      format: PixelFormat[this.format],
      useHardwareAcceleration: this.useHardwareAcceleration,
      bufferCount: this.bufferCount
    });
  }

  /**
   * @brief 从JSON创建配置
   */
  static fromJson(json: string): CameraConfig {
    try {
      const obj: JsonConfigObject = JSON.parse(json) as JsonConfigObject;
      const config = new CameraConfig(
        obj.width || 640,
        obj.height || 480,
        obj.fps || 30,
        obj.format || PixelFormat.RGBA_8888
      );
      config.useHardwareAcceleration = obj.useHardwareAcceleration !== false;
      config.bufferCount = obj.bufferCount || 3;
      return config;
    } catch {
      return new CameraConfig();
    }
  }

  // ==========================================================================
  // 链式调用方法（Builder模式）
  // ==========================================================================

  /**
   * @brief 设置分辨率
   */
  setResolution(width: number, height: number): CameraConfig {
    this.width = width;
    this.height = height;
    return this;
  }

  /**
   * @brief 设置帧率
   */
  setFps(fps: number): CameraConfig {
    this.fps = fps;
    return this;
  }

  /**
   * @brief 设置像素格式
   */
  setFormat(format: PixelFormat): CameraConfig {
    this.format = format;
    return this;
  }

  /**
   * @brief 启用/禁用硬件加速
   */
  setHardwareAcceleration(enable: boolean): CameraConfig {
    this.useHardwareAcceleration = enable;
    return this;
  }
}

/**
 * @brief 预设配置接口
 */
export interface ConfigPreset {
  VGA: CameraConfig;
  HD: CameraConfig;
  FULL_HD: CameraConfig;
  HIGH_FPS: CameraConfig;
}

/**
 * @brief 预设配置常量
 */
export const ConfigPresets: ConfigPreset = {
  VGA: CameraConfig.vga(),
  HD: CameraConfig.hd(),
  FULL_HD: CameraConfig.fullHd(),
  HIGH_FPS: CameraConfig.highFps()
};
