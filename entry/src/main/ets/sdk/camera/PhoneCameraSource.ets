/**
 * ============================================================================
 * PhoneCameraSource.ets - 手机摄像头实现
 * ============================================================================
 *
 * 【文件说明】
 * 本文件实现了使用手机摄像头作为数据源的 ICameraSource
 * 使用 HarmonyOS 的 @ohos.multimedia.camera API
 *
 * 【设计原则应用】
 * 1. 【单一职责原则 SRP】
 *    - 只负责手机摄像头的操作
 *    - 不包含渲染逻辑
 *    - 不包含业务逻辑
 *
 * 2. 【依赖倒置原则 DIP】
 *    - 实现 ICameraSource 接口
 *    - 依赖接口而非具体实现
 *
 * 3. 【开闭原则 OCP】
 *    - 对扩展开放：可以添加新的功能
 *    - 对修改封闭：修改不影响其他相机实现
 *
 * 【新人学习笔记】
 * - "实现"：接口的具体行为
 * - "@ohos.multimedia.camera"：HarmonyOS 相机模块
 * - "Promise"：异步操作的结果
 *
 * 【Android类比】
 * 类似于 Android 的 Camera2 API 或 CameraX 实现
 *
 * ============================================================================
 */

import { camera } from '@kit.CameraKit';
import { abilityAccessCtrl, Permissions } from '@kit.AbilityKit';
import { BusinessError } from '@kit.BasicServicesKit';
import { image } from '@kit.ImageKit';
import cameraNapi from 'libentry.so';

import {
  ICameraSource,
  CameraState,
  CameraError,
  CameraErrorType,
  FrameCallback,
  ICameraEventListener,
  CameraDevice,
  ICameraSourceFactory,
  CameraPosition,
  CameraType
} from './CameraExports';
import { CameraConfig } from '../../data/models/CameraConfig';

// ============================================================================
// 手机摄像头实现
// ============================================================================

/**
 * @brief 手机摄像头实现
 *
 * 【设计模式】策略模式的具体实现
 * - 实现手机摄像头的策略
 * - 使用 HarmonyOS Camera API
 *
 * 【设计原则：单一职责 SRP】
 * - 只负责手机摄像头的操作
 * - 打开、关闭、预览等
 *
 * 【新人学习笔记】
 * - "实现类"：提供接口的具体行为
 * - "封装"：隐藏复杂的 HarmonyOS API
 * - "异步编程"：使用 Promise 处理异步操作
 *
 * 【HarmonyOS Camera API 流程】
 * 1. 获取 CameraManager
 * 2. 获取支持的相机列表
 * 3. 创建 CameraInput
 * 4. 创建 PreviewOutput（使用 XComponent 的 SurfaceId）
 * 5. 创建 CaptureSession
 * 6. 配置 CaptureSession（添加输入和输出）
 * 7. 启动 CaptureSession
 *
 * 【Android类比】
 * 类似于 Android 的 Camera2 实现：
 * - CameraManager → CameraManager
 * - CameraDevice → CameraDevice
 * - CameraCaptureSession → CaptureSession
 * - CaptureRequest → CaptureRequest
 */
export class PhoneCameraSource implements ICameraSource {
  // ==========================================================================
  // 私有成员变量
  // ==========================================================================

  /** SurfaceId - XComponent 的 surface ID */
  private readonly surfaceId: string;

  /** 日志标签 */
  private readonly TAG: string = 'PhoneCameraSource';

  /** 当前状态 */
  private state: CameraState = CameraState.IDLE;

  /** 最后的错误 */
  private lastError?: CameraError;

  /** 帧数据回调 */
  private frameCallback: FrameCallback | null = null;

  /** 事件监听器列表 */
  private readonly eventListeners: Set<ICameraEventListener>;

  /** HarmonyOS 相机管理器 */
  private cameraManager: camera.CameraManager | null = null;

  /** HarmonyOS 相机输入 */
  private cameraInput: camera.CameraInput | null = null;

  /** HarmonyOS 预览输出 */
  private previewOutput: camera.PreviewOutput | null = null;

  /** HarmonyOS 视频输出（用于获取帧数据） */
  private videoOutput: camera.VideoOutput | null = null;

  /** HarmonyOS 捕获会话 */
  private captureSession: camera.CaptureSession | null = null;

  /** 当前配置 */
  private currentConfig: CameraConfig | null = null;

  /** 相机设备列表 */
  private cameraDevices: camera.CameraDevice[] = [];

  /** 当前使用的相机设备 */
  private currentCameraDevice: camera.CameraDevice | null = null;

  /** CameraInput 是否已打开 */
  private cameraInputOpened: boolean = false;

  /** ConsumerSurface的surfaceId (C++层) */
  private consumerSurfaceId: string | null = null;

  // ==========================================================================
  // 构造函数
  // ==========================================================================

  /**
   * @brief 构造函数
   *
   * @param surfaceId XComponent 的 surfaceId
   */
  constructor(surfaceId: string) {
    this.surfaceId = surfaceId;
    this.eventListeners = new Set<ICameraEventListener>();
    this.log(`PhoneCameraSource created with surfaceId: ${surfaceId}`);
  }

  // ==========================================================================
  // ICameraSource 接口实现
  // ==========================================================================

  /**
   * @brief 打开相机
   *
   * 【实现步骤】
   * 1. 请求相机权限
   * 2. 获取 CameraManager
   * 3. 获取支持的相机列表
   * 4. 更新状态为 OPENED
   *
   * @return Promise<boolean> 是否成功
   */
  async open(): Promise<boolean> {
    this.log('open called');

    // 检查当前状态
    if (this.state === CameraState.OPENED || this.state === CameraState.PREVIEWING) {
      this.log('Camera already opened');
      return true;
    }

    this.updateState(CameraState.OPENING);

    try {
      // 步骤1: 请求相机权限
      /**
       * 【HarmonyOS 权限请求】
       * - 需要请求 ohos.permission.CAMERA 权限
       * - 使用 abilityAccessCtrl.requestPermissionsFromUser
       */
      const hasPermission = await this.requestCameraPermission();
      if (!hasPermission) {
        this.lastError = CameraError.permissionDenied();
        this.updateState(CameraState.ERROR);
        this.notifyError(this.lastError);
        return false;
      }

      // 步骤2: 获取 CameraManager
      /**
       * 【HarmonyOS API】
       * - camera.getCameraManager() 获取相机管理器
       * - 需要传入 context（这里使用当前应用上下文）
       */
      this.cameraManager = camera.getCameraManager(getContext(this));
      if (!this.cameraManager) {
        this.lastError = CameraError.deviceNotFound('无法获取相机管理器');
        this.updateState(CameraState.ERROR);
        this.notifyError(this.lastError);
        return false;
      }

      // 步骤3: 获取支持的相机列表
      /**
       * 【HarmonyOS API】
       * - cameraManager.getSupportedCameras() 获取相机列表
       * - 返回 camera.CameraDevice[] 数组
       */
      this.cameraDevices = await this.cameraManager.getSupportedCameras();
      if (this.cameraDevices.length === 0) {
        this.lastError = CameraError.deviceNotFound('没有可用的相机');
        this.updateState(CameraState.ERROR);
        this.notifyError(this.lastError);
        return false;
      }

      // 默认使用后置摄像头（第一个）
      this.currentCameraDevice = this.cameraDevices[0];
      this.log(`Found ${this.cameraDevices.length} camera(s), using: ${this.currentCameraDevice.cameraId}`);

      // 步骤4: 创建 CameraInput（但不启动预览）
      /**
       * 【HarmonyOS API】
       * - cameraManager.createCameraInput() 创建相机输入
       * - 传入 camera.CameraDevice 对象
       * - 错误通过 try-catch 处理
       */
      this.cameraInput = this.cameraManager.createCameraInput(this.currentCameraDevice);

      this.log('Camera opened successfully');
      this.updateState(CameraState.OPENED);
      return true;

    } catch (error) {
      this.logError(`open failed: ${JSON.stringify(error)}`);
      this.lastError = CameraError.unknown(`打开相机失败: ${JSON.stringify(error)}`);
      this.updateState(CameraState.ERROR);
      this.notifyError(this.lastError);
      return false;
    }
  }

  /**
   * @brief 关闭相机
   *
   * 【实现步骤】
   * 1. 停止预览（如果正在预览）
   * 2. 停止捕获会话
   * 3. 释放资源
   * 4. 更新状态为 IDLE
   *
   * @return Promise<void>
   */
  async close(): Promise<void> {
    this.log('close called');

    // 如果正在预览，先停止
    if (this.state === CameraState.PREVIEWING) {
      await this.stopPreview();
    }

    try {
      // 停止捕获会话
      if (this.captureSession) {
        await this.captureSession.stop();
        await this.captureSession.release();
        this.captureSession = null;
      }

      // 释放预览输出
      if (this.previewOutput) {
        await this.previewOutput.release();
        this.previewOutput = null;
      }

      // 关闭相机输入
      if (this.cameraInput && this.cameraInputOpened) {
        await this.cameraInput.close();
        this.cameraInputOpened = false;
      }
      this.cameraInput = null;

      this.currentCameraDevice = null;
      this.cameraDevices = [];

      this.log('Camera closed successfully');
      this.updateState(CameraState.IDLE);

    } catch (error) {
      this.logError(`close failed: ${JSON.stringify(error)}`);
      this.lastError = CameraError.unknown(`关闭相机失败: ${JSON.stringify(error)}`);
    }
  }

  /**
   * @brief 启动预览
   *
   * 【实现步骤】
   * 1. 检查前置条件
   * 2. 创建 CaptureSession
   * 3. 创建 PreviewOutput（使用 XComponent 的 surfaceId）
   * 4. 配置 CaptureSession（添加输入和输出）
   * 5. 启动 CaptureSession
   * 6. 更新状态为 PREVIEWING
   *
   * @param config 视频配置
   * @return Promise<boolean> 是否成功
   */
  async startPreview(config: CameraConfig): Promise<boolean> {
    this.log(`startPreview called: ${config.toJson()}, current state: ${this.getStateString()}`);

    // 检查状态 - 如果已经在预览，先停止
    if (this.state === CameraState.PREVIEWING) {
      this.log('Already previewing, stopping first...');
      await this.stopPreview();
      // 等待一小段时间确保资源完全释放
      await new Promise<void>(resolve => setTimeout(resolve, 100));
    }

    // 如果相机未打开，先打开
    if (this.state !== CameraState.OPENED) {
      this.log('Camera not opened, opening...');
      const opened = await this.open();
      if (!opened) {
        this.log('Failed to open camera');
        return false;
      }
    }

    this.updateState(CameraState.STARTING_PREVIEW);

    try {
      this.currentConfig = config;

      // 检查相机管理器是否有效
      if (!this.cameraManager) {
        this.log('CameraManager is null, creating...');
        this.cameraManager = camera.getCameraManager(getContext(this));
        if (!this.cameraManager) {
          this.lastError = CameraError.deviceNotFound('无法获取相机管理器');
          this.updateState(CameraState.ERROR);
          this.notifyError(this.lastError);
          return false;
        }
      }

      // 检查相机设备是否有效
      if (!this.currentCameraDevice) {
        this.log('CurrentCameraDevice is null, getting cameras...');
        this.cameraDevices = await this.cameraManager.getSupportedCameras();
        if (this.cameraDevices.length === 0) {
          this.lastError = CameraError.deviceNotFound('没有可用的相机');
          this.updateState(CameraState.ERROR);
          this.notifyError(this.lastError);
          return false;
        }
        this.currentCameraDevice = this.cameraDevices[0];
      }

      // 步骤1: 确保相机输入已创建并打开
      /**
       * 【HarmonyOS Camera 生命周期说明】
       * - CameraInput 一旦 close() 后，其底层 native 对象会被销毁
       * - 已销毁的 CameraInput 不能重新调用 open()
       * - 【关键修复】每次 stopPreview 后重新 startPreview，都需要创建新的 CameraInput
       *
       * 【错误现象】
       * - 如果尝试对已 close 的 CameraInput 调用 open()
       * - 会报错：CameraInput::Open() deviceObj is nullptr
       */
      if (!this.cameraInputOpened) {
        // 需要创建新的 CameraInput
        if (!this.cameraManager) {
          this.lastError = CameraError.unknown('相机管理器未初始化');
          this.updateState(CameraState.ERROR);
          return false;
        }

        if (!this.currentCameraDevice) {
          this.lastError = CameraError.unknown('相机设备未初始化');
          this.updateState(CameraState.ERROR);
          return false;
        }

        // 【关键修复】创建全新的 CameraInput 实例
        this.cameraInput = this.cameraManager.createCameraInput(this.currentCameraDevice);
        this.log('Created new CameraInput instance');

        // 现在可以安全地打开它
        await this.cameraInput.open();
        this.cameraInputOpened = true;
        this.log('CameraInput opened');
      }

      // 步骤2: 创建 ConsumerSurface（C++层）
      /**
       * 【新架构：ConsumerSurface】
       * - 在C++层创建ConsumerSurface (OH_NativeImage)
       * - 获取其surfaceId用于相机PreviewOutput
       * - C++层将直接获取相机帧数据
       * - ArkTS层只负责相机管理
       */
      const consumerSurfaceId: string = cameraNapi.createConsumerSurface(config.width, config.height);
      if (!consumerSurfaceId) {
        this.lastError = CameraError.unknown('创建 ConsumerSurface 失败');
        this.updateState(CameraState.ERROR);
        this.notifyError(this.lastError);
        return false;
      }

      this.log(`ConsumerSurface created: ${consumerSurfaceId}`);
      this.consumerSurfaceId = consumerSurfaceId;

      // 步骤3: 创建 CaptureSession
      if (!this.cameraManager) {
        this.lastError = CameraError.unknown('相机管理器未初始化');
        this.updateState(CameraState.ERROR);
        return false;
      }

      this.captureSession = this.cameraManager.createCaptureSession();

      // 步骤4: 创建 PreviewOutput（使用 ConsumerSurface 的 surfaceId）
      /**
       * 【关键变化】
       * - PreviewOutput 输出到 ConsumerSurface
       * - C++层从 ConsumerSurface 获取帧数据
       * - 不再直接输出到 XComponent surface
       * - C++层处理后渲染到 XComponent
       */
      const previewProfile: camera.Profile = {
        // 使用 YUV_420_SP 格式
        format: camera.CameraFormat.CAMERA_FORMAT_YUV_420_SP,
        size: {
          width: config.width,
          height: config.height
        }
      };

      this.previewOutput = this.cameraManager.createPreviewOutput(
        previewProfile,
        consumerSurfaceId  // 使用 ConsumerSurface 的 surfaceId
      );

      // 步骤5: 配置 CaptureSession
      /**
       * 【配置】
       * - 添加 CameraInput
       * - 添加 PreviewOutput (到 ConsumerSurface)
       */
      await this.captureSession.beginConfig();
      this.captureSession.addInput(this.cameraInput);
      this.captureSession.addOutput(this.previewOutput);
      await this.captureSession.commitConfig();

      // 步骤6: 初始化 C++ 层渲染目标（XComponent surfaceId）
      this.log('Initializing C++ layer render target...');

      // 初始化帧桥接器并设置渲染目标
      const initialized: boolean = cameraNapi.initFrameBridge(config.width, config.height, config.fps);
      if (!initialized) {
        this.lastError = CameraError.unknown('初始化 C++ 帧桥接器失败');
        this.updateState(CameraState.ERROR);
        this.notifyError(this.lastError);
        cameraNapi.releaseConsumerSurface();
        this.consumerSurfaceId = null;
        return false;
      }

      // 设置渲染目标 Surface（XComponent 的 surfaceId）
      const surfaceSet: boolean = cameraNapi.setFrameBridgeSurface(this.surfaceId);
      if (!surfaceSet) {
        this.lastError = CameraError.unknown('设置 C++ 渲染 Surface 失败');
        this.updateState(CameraState.ERROR);
        this.notifyError(this.lastError);
        cameraNapi.releaseConsumerSurface();
        this.consumerSurfaceId = null;
        return false;
      }

      this.log('✓ C++ layer render target initialized successfully!');

      // 步骤7: 启动预览
      await this.captureSession.start();

      this.log('Preview started successfully');

      // 步骤8: 启动 C++ 层帧获取
      cameraNapi.startConsumerSurfaceAcquisition();

      // 步骤9: 启动帧处理管道
      cameraNapi.startFrameProcessing();

      this.log('✓ C++ layer frame acquisition started');
      this.log('✓ C++ layer frame processing started');
      this.log('📷 Data flow: Camera → ConsumerSurface → C++ Processing → XComponent');

      this.updateState(CameraState.PREVIEWING);
      return true;

    } catch (error) {
      this.logError(`startPreview failed: ${JSON.stringify(error)}`);
      this.lastError = CameraError.unknown(`启动预览失败: ${JSON.stringify(error)}`);
      this.updateState(CameraState.ERROR);
      this.notifyError(this.lastError);

      // 清理资源
      if (this.captureSession) {
        try {
          await this.captureSession.release();
        } catch (e) {
          // 忽略清理错误
        }
        this.captureSession = null;
      }

      if (this.consumerSurfaceId) {
        cameraNapi.releaseConsumerSurface();
        this.consumerSurfaceId = null;
      }

      return false;
    }
  }

  /**
   * @brief 停止预览
   *
   * 【实现说明】
   * - 停止 C++ 层帧获取
   * - 停止 C++ 层帧处理
   * - 停止 CaptureSession
   * - 释放 PreviewOutput
   * - 释放 ConsumerSurface
   * - 【重要】关闭 CameraInput，确保完全释放资源
   *
   * @return Promise<void>
   */
  async stopPreview(): Promise<void> {
    this.log('stopPreview called');

    if (this.state !== CameraState.PREVIEWING) {
      this.log(`Not previewing, current state: ${this.getStateString()}`);
      return;
    }

    this.updateState(CameraState.STOPPING_PREVIEW);

    try {
      // 停止 C++ 层帧获取
      cameraNapi.stopConsumerSurfaceAcquisition();

      // 停止 C++ 层帧处理
      cameraNapi.stopFrameProcessing();

      // 停止捕获会话
      if (this.captureSession) {
        try {
          await this.captureSession.stop();
          this.log('CaptureSession stopped');
        } catch (e) {
          this.logError(`Failed to stop CaptureSession: ${JSON.stringify(e)}`);
        }
        this.captureSession = null;
      }

      // 释放预览输出
      if (this.previewOutput) {
        try {
          await this.previewOutput.release();
          this.log('PreviewOutput released');
        } catch (e) {
          this.logError(`Failed to release PreviewOutput: ${JSON.stringify(e)}`);
        }
        this.previewOutput = null;
      }

      // 释放 ConsumerSurface
      if (this.consumerSurfaceId) {
        cameraNapi.releaseConsumerSurface();
        this.consumerSurfaceId = null;
        this.log('ConsumerSurface released');
      }

      // 关闭相机输入
      if (this.cameraInput) {
        if (this.cameraInputOpened) {
          try {
            await this.cameraInput.close();
            this.cameraInputOpened = false;
            this.log('CameraInput closed');
          } catch (e) {
            this.logError(`Failed to close CameraInput: ${JSON.stringify(e)}`);
          }
        }
        // 始终置空cameraInput引用，确保下次能创建新的
        this.cameraInput = null;
      }

      this.log('Preview stopped successfully');
      // 状态回到 OPENED
      this.updateState(CameraState.OPENED);

    } catch (error) {
      this.logError(`stopPreview failed: ${JSON.stringify(error)}`);
      this.lastError = CameraError.unknown(`停止预览失败: ${JSON.stringify(error)}`);
      // 即使失败也要重置状态
      this.updateState(CameraState.OPENED);
    }
  }

  /**
   * @brief 获取状态字符串（用于日志）
   *
   * @return 状态字符串
   */
  private getStateString(): string {
    switch (this.state) {
      case CameraState.IDLE:
        return 'IDLE';
      case CameraState.OPENING:
        return 'OPENING';
      case CameraState.OPENED:
        return 'OPENED';
      case CameraState.STARTING_PREVIEW:
        return 'STARTING_PREVIEW';
      case CameraState.PREVIEWING:
        return 'PREVIEWING';
      case CameraState.STOPPING_PREVIEW:
        return 'STOPPING_PREVIEW';
      case CameraState.ERROR:
        return 'ERROR';
      default:
        return 'UNKNOWN';
    }
  }

  /**
   * @brief 处理视频帧（C++层集成）
   *
   * @return 当前状态
   *
   * @return 当前状态
   */
  getState(): CameraState {
    return this.state;
  }

  /**
   * @brief 获取最后的错误
   *
   * @return 最后的错误
   */
  getLastError(): CameraError | undefined {
    return this.lastError;
  }

  /**
   * @brief 设置帧数据回调
   *
   * 【说明】
   * - 对于直接渲染到 Surface 的方式，帧回调不是必需的
   * - 但接口要求支持帧回调
   * - 保留此方法以备将来扩展（如需要处理帧数据）
   *
   * @param callback 帧数据回调函数
   */
  setFrameCallback(callback: FrameCallback | null): void {
    this.frameCallback = callback;
    /**
     * 【注意】
     * - 当前实现直接渲染到 Surface，不需要帧回调
     * - 如果需要帧数据（如截图、分析），可以使用 VideoOutput
     * - 或使用 ImageReader 接收帧数据
     */
  }

  /**
   * @brief 添加事件监听器
   *
   * @param listener 监听器
   */
  addEventListener(listener: ICameraEventListener): void {
    this.eventListeners.add(listener);
    this.log(`Event listener added, total: ${this.eventListeners.size}`);
  }

  /**
   * @brief 移除事件监听器
   *
   * @param listener 监听器
   */
  removeEventListener(listener: ICameraEventListener): void {
    this.eventListeners.delete(listener);
    this.log(`Event listener removed, total: ${this.eventListeners.size}`);
  }

  /**
   * @brief 释放资源
   *
   * @return Promise<void>
   */
  async release(): Promise<void> {
    this.log('release called');
    await this.close();
    this.eventListeners.clear();
  }

  // ==========================================================================
  // 私有辅助方法
  // ==========================================================================

  /**
   * @brief 请求相机权限
   *
   * @return Promise<boolean> 是否有权限
   */
  private async requestCameraPermission(): Promise<boolean> {
    try {
      /**
       * 【HarmonyOS 权限 API】
       * - abilityAccessCtrl.createAtManager() 创建权限管理器
       * - requestPermissionsFromUser() 请求权限
       */
      const atManager = abilityAccessCtrl.createAtManager();

      const permissions: Array<Permissions> = ['ohos.permission.CAMERA'];

      /**
       * 【说明】
       * - requestPermissionsFromUser 需要传入 context
       * - 这里使用 getContext(this) 获取当前上下文
       */
      const result = await atManager.requestPermissionsFromUser(getContext(this), permissions);

      const granted = result.authResults[0] === 0; // 0 表示授权成功

      this.log(`Camera permission ${granted ? 'granted' : 'denied'}`);

      return granted;

    } catch (error) {
      this.logError(`requestCameraPermission failed: ${JSON.stringify(error)}`);
      return false;
    }
  }

  /**
   * @brief 更新状态并通知监听器
   *
   * @param newState 新状态
   */
  private updateState(newState: CameraState): void {
    const oldState = this.state;
    this.state = newState;

    this.log(`State changed: ${oldState} -> ${newState}`);

    // 通知所有监听器
    this.eventListeners.forEach(listener => {
      try {
        if (listener.onStateChanged) {
          listener.onStateChanged(newState);
        }
      } catch (error) {
        this.logError(`Error in state listener: ${JSON.stringify(error)}`);
      }
    });
  }

  /**
   * @brief 通知监听器错误
   *
   * @param error 错误信息
   */
  private notifyError(error: CameraError): void {
    this.eventListeners.forEach(listener => {
      try {
        if (listener.onError) {
          listener.onError(error);
        }
      } catch (err) {
        this.logError(`Error in error listener: ${JSON.stringify(err)}`);
      }
    });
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
// 手机摄像头工厂
// ============================================================================

/**
 * @brief 手机摄像头工厂
 *
 * 【设计模式】工厂方法模式
 * - 创建 PhoneCameraSource 实例
 * - 隐藏创建细节
 *
 * 【设计原则：单一职责 SRP】
 * - 只负责创建手机摄像头实例
 *
 * 【新人学习笔记】
 * - "工厂"：创建对象的模式
 * - "封装"：隐藏创建细节
 *
 * 【Android类比】
 * 类似于 CameraX 的 ProcessCameraProvider.getInstance()
 */
export class PhoneCameraSourceFactory implements ICameraSourceFactory {
  private readonly TAG: string = 'PhoneCameraSourceFactory';

  /**
   * @brief 创建相机数据源
   *
   * @param surfaceId XComponent 的 surfaceId
   * @return 相机数据源实例
   */
  createCameraSource(surfaceId: string): ICameraSource {
    this.log(`Creating PhoneCameraSource with surfaceId: ${surfaceId}`);
    return new PhoneCameraSource(surfaceId);
  }

  /**
   * @brief 获取支持的相机列表
   *
   * @return Promise<CameraDevice[]> 相机设备信息列表
   */
  async getSupportedCameras(): Promise<CameraDevice[]> {
    this.log('Getting supported cameras');

    try {
      const cameraManager = camera.getCameraManager(getContext(this));

      const devices = await cameraManager.getSupportedCameras();

      /**
       * 【数据转换】
       * - 将 HarmonyOS 的 camera.CameraDevice 转换为我们的 CameraDevice
       * - 便于上层使用
       */
      const result: CameraDevice[] = [];

      for (const device of devices) {
        const cameraDevice = new CameraDevice(
          device.cameraId,
          this.getCameraDisplayName(device),
          this.mapCameraPosition(device.cameraPosition),
          CameraType.BUILT_IN
        );
        result.push(cameraDevice);
      }

      this.log(`Found ${result.length} camera(s)`);

      return result;

    } catch (error) {
      this.logError(`getSupportedCameras failed: ${JSON.stringify(error)}`);
      return [];
    }
  }

  /**
   * @brief 获取默认相机
   *
   * @param position 首选位置（后置/前置）
   * @return Promise<CameraDevice | undefined> 默认相机
   */
  async getDefaultCamera(position: 'back' | 'front' = 'back'): Promise<CameraDevice | undefined> {
    this.log(`getDefaultCamera called with position: ${position}`);

    try {
      const cameraManager = camera.getCameraManager(getContext(this));
      const devices = await cameraManager.getSupportedCameras();

      if (devices.length === 0) {
        return undefined;
      }

      // 首选后置相机
      const preferredPosition = position === 'back'
        ? camera.CameraPosition.CAMERA_POSITION_BACK
        : camera.CameraPosition.CAMERA_POSITION_FRONT;

      // 查找首选位置的相机
      for (const device of devices) {
        if (device.cameraPosition === preferredPosition) {
          return new CameraDevice(
            device.cameraId,
            this.getCameraDisplayName(device),
            this.mapCameraPosition(device.cameraPosition),
            CameraType.BUILT_IN
          );
        }
      }

      // 如果没找到首选位置，返回第一个相机
      const firstDevice = devices[0];
      return new CameraDevice(
        firstDevice.cameraId,
        this.getCameraDisplayName(firstDevice),
        this.mapCameraPosition(firstDevice.cameraPosition),
        CameraType.BUILT_IN
      );

    } catch (error) {
      this.logError(`getDefaultCamera failed: ${JSON.stringify(error)}`);
      return undefined;
    }
  }

  /**
   * @brief 获取相机显示名称
   *
   * @param device HarmonyOS 相机设备
   * @return 显示名称
   */
  private getCameraDisplayName(device: camera.CameraDevice): string {
    const position = device.cameraPosition === camera.CameraPosition.CAMERA_POSITION_BACK ?
      '后置' : '前置';
    return `${position}摄像头 (${device.cameraId})`;
  }

  /**
   * @brief 映射相机位置
   *
   * @param position HarmonyOS 相机位置
   * @return 我们的相机位置
   */
  private mapCameraPosition(position: camera.CameraPosition): CameraPosition {
    switch (position) {
      case camera.CameraPosition.CAMERA_POSITION_FRONT:
        return CameraPosition.FRONT;
      case camera.CameraPosition.CAMERA_POSITION_BACK:
        return CameraPosition.BACK;
      default:
        return CameraPosition.EXTERNAL;
    }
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
 * @brief 创建手机摄像头工厂
 *
 * @return 相机数据源工厂
 */
export function createPhoneCameraSourceFactory(): ICameraSourceFactory {
  return new PhoneCameraSourceFactory();
}

/**
 * @brief 创建手机摄像头
 *
 * @param surfaceId XComponent 的 surfaceId
 * @return 相机数据源
 */
export function createPhoneCameraSource(surfaceId: string): ICameraSource {
  return new PhoneCameraSource(surfaceId);
}
