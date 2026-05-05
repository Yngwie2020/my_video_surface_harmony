/**
 * ============================================================================
 * Index.ets - 相机预览主页面（UI层）
 * ============================================================================
 *
 * 【文件说明】
 * 本文件是相机预览应用的主页面
 * 它负责UI渲染和用户交互
 *
 * 【设计原则应用】
 * 1. 【单一职责原则 SRP】
 *    - 只负责UI渲染和用户交互
 *    - 不包含业务逻辑实现
 *    - 不包含数据持久化逻辑
 *
 * 2. 【依赖倒置原则 DIP】
 *    - 依赖CameraViewModel接口
 *    - 不依赖具体的业务实现
 *
 * 3. 【接口隔离原则 ISP】
 *    - 只使用ViewModel提供的必要方法
 *    - 不直接访问下层组件
 *
 * 4. 【迪米特法则 LoD】
 *    - 只与ViewModel通信
 *    - 不直接访问Manager、SDK或UseCase
 *
 * 【新人学习笔记】
 * - "@Entry"：标记这是一个页面入口
 * - "@Component"：标记这是一个UI组件
 * - "build()方法"：构建UI的方法
 * - "生命周期方法"：aboutToAppear、aboutToDisappear等
 *
 * 【Android类比】
 * 类似于Android的Activity或Fragment
 *
 * ============================================================================
 */

import { CameraViewModel, CameraUiState } from '../viewmodel/CameraViewModel';
import { ResolutionPreset } from '../data/models/CameraConfig';
import { getCameraViewModel, cleanupApp } from '../di/DIContainer';

// ============================================================================
// Index页面 - 相机预览主页面
// ============================================================================

/**
 * @brief 相机预览主页面
 *
 * 【设计模式】被动视图模式 (Passive View Pattern)
 * - UI是完全被动的
 * - 所有业务逻辑由ViewModel处理
 *
 * 【设计模式】观察者模式 (Observer Pattern)
 * - 监听ViewModel的状态变化
 * - 状态变化时更新UI
 *
 * 【设计原则：单一职责 SRP】
 * - 只负责UI渲染和用户交互
 * - 不包含业务逻辑
 *
 * 【设计原则：依赖倒置 DIP】
 * - 依赖ViewModel
 * - 不依赖具体的业务实现
 *
 * 【新人学习笔记】
 * - "@Entry"：页面入口标记
 * - "@Component"：UI组件标记
 * - "struct"：结构体，类似于类的简化版
 *
 * 【Android类比】
 * 类似于Android的Activity或Compose UI的Screen
 */
@Entry
@Component
struct Index {
  // ==========================================================================
  // ViewModel - 业务逻辑桥梁
  // ==========================================================================

  /**
   * 相机ViewModel
   *
   * 【设计原则：依赖注入 + 迪米特法则】
   * - UI层只依赖ViewModel，不直接依赖下层组件
   * - 通过DIContainer获取ViewModel，隐藏所有依赖注入细节
   * - 符合严格的分层架构：UI → ViewModel → Business → Service
   *
   * 【架构说明】
   * - Index.ets 只知道 CameraViewModel
   * - 所有依赖注入由 DIContainer 管理
   * - 跨层依赖被完全隔离
   */
  private viewModel: CameraViewModel = getCameraViewModel();

  // ==========================================================================
  // UI状态变量 - 响应式UI
  // ==========================================================================

  /**
   * 状态消息
   *
   * 【新人学习笔记】
   * - "@State"：ArkTS的响应式装饰器
   * - 当这个变量的值变化时，UI会自动重新渲染
   * - 类似于React的useState或SwiftUI的@State
   *
   * 【Android类比】
   * 类似于Android的LiveData或StateFlow
   */
  @State private statusMessage: string = '初始化中...';

  /**
   * 是否正在预览
   */
  @State private isPreviewing: boolean = false;

  /**
   * XComponent 的可见性（通过 opacity 控制）
   *
   * 【关键修复】
   * - 当不预览时，XComponent 完全透明（opacity = 0）
   * - 这样即使 Surface 有旧帧，用户也看不到
   * - 配合黑色背景，确保用户只看到黑屏
   */
  @State private xComponentOpacity: number = 0;

  /**
   * 是否已准备（可以启动预览）
   */
  @State private isReady: boolean = false;

  /**
   * 是否有错误
   */
  @State private hasError: boolean = false;

  /**
   * 错误信息
   */
  @State private errorMessage: string = '';

  /**
   * 当前分辨率
   */
  @State private resolution: string = '';

  /**
   * 帧计数
   */
  @State private frameCount: number = 0;


  /**
   * 当前选择的分辨率预设
   */
  @State private currentPreset: ResolutionPreset = ResolutionPreset.VGA;

  /**
   * 是否正在初始化
   */
  @State private isInitializing: boolean = true;

  // ==========================================================================
  // UI组件引用
  // ==========================================================================

  /**
   * XComponent控制器
   *
   * 【新人学习笔记】
   * - XComponent是鸿蒙的Native渲染组件
   * - 类似于Android的SurfaceView
   * - Controller用于获取XComponent的ID
   *
   * 【Android类比】
   * 类似于SurfaceView的引用或TextureView的引用
   */
  private xComponentController: XComponentController = new XComponentController();

  // ==========================================================================
  // 生命周期方法
  // ==========================================================================

  /**
   * @brief 页面即将显示
   *
   * 【调用时机】
   * - 页面首次创建时
   * - 从后台返回前台时
   *
   * 【新人学习笔记】
   * - "aboutToAppear"：类似于Android的onStart
   * - 在这里初始化UI和注册监听
   *
   * 【Android类比】
   * 类似于Activity的onCreate或onStart
   */
  aboutToAppear(): void {
    console.info('[Index] aboutToAppear called');

    // 注册状态更新回调
    /**
     * 【设计模式：回调模式】
     * - 当ViewModel的状态变化时，这个回调会被调用
     * - 在回调中更新@State变量
     * - ArkTS检测到@State变量变化，自动重新渲染UI
     *
     * 【新人学习笔记】
     * - ViewModel通过回调通知UI状态变化
     * - UI在回调中更新@State变量
     * - ArkTS自动重新渲染UI
     */
    this.viewModel.setStateUpdateCallback(() => {
      this.updateUiFromViewModel();
    });

    // 初始更新UI
    this.updateUiFromViewModel();

    // 完成初始化
    this.isInitializing = false;
  }

  /**
   * @brief 页面即将消失
   *
   * 【调用时机】
   * - 用户返回时
   * - 页面被销毁时
   *
   * 【新人学习笔记】
   * - "aboutToDisappear"：类似于Android的onDestroy
   * - 在这里清理资源，避免内存泄漏
   *
   * 【Android类比】
   * 类似于Activity的onDestroy
   */
  async aboutToDisappear(): Promise<void> {
    console.info('[Index] aboutToDisappear called');

    // 清理应用资源
    /**
     * 【设计原则：资源管理】
     * - 页面销毁时必须清理资源
     * - 避免内存泄漏和资源占用
     * - 使用 DIContainer 统一管理资源清理
     *
     * 【架构说明】
     * - cleanupApp() 会调用 DIContainer.cleanup()
     * - DIContainer 会依次清理 ViewModel、Manager、Service 等所有资源
     */
    await cleanupApp();
  }

  // ==========================================================================
  // UI组件事件处理
  // ==========================================================================

  /**
   * @brief XComponent加载完成回调
   *
   * 【调用时机】
   * - XComponent首次加载到DOM树时
   * - 可以安全地获取xComponentId
   *
   * 【业务流程】
   * 1. 获取XComponent的surfaceId
   * 2. 传递给ViewModel
   * 3. ViewModel会初始化相机并更新状态
   *
   * 【Android类比】
   * 类似于SurfaceHolder.Callback.surfaceCreated()
   */
  private async handleXComponentLoad(): Promise<void> {
    console.info('[Index] XComponent loaded');

    // 获取surfaceId
    /**
     * 【新人学习笔记】
     * - XComponentController.getXComponentSurfaceId()获取ID
     * - 这个ID用于定位XComponent对应的Native Window
     * 必须在onLoad回调中获取，否则可能返回空字符串
     */
    const surfaceId = this.xComponentController.getXComponentSurfaceId();

    if (!surfaceId) {
      console.error('[Index] Failed to get surfaceId');
      return;
    }

    console.info('[Index] surfaceId: ' + surfaceId);

    // 设置Surface并初始化相机
    /**
     * 【设计原则：异步操作】
     * - setSurface 现在是异步的
     * - 需要使用 async/await 处理
     * - 初始化相机需要时间
     *
     * 【设计原则：单一职责】
     * - UI只负责调用ViewModel
     * - ViewModel负责业务逻辑
     * - CameraService负责相机操作
     */
    const success = await this.viewModel.setSurface(surfaceId);

    if (!success) {
      console.error('[Index] Failed to initialize camera');
    }
  }

  /**
   * @brief XComponent销毁回调
   *
   * 【调用时机】
   * - XComponent从DOM树移除时
   * - 页面销毁时
   *
   * 【Android类比】
   * 类似于SurfaceHolder.Callback.surfaceDestroyed()
   */
  private handleXComponentDestroy(): void {
    console.info('[Index] XComponent destroyed');
    // ViewModel会在aboutToDisappear中处理资源释放
  }

  // ==========================================================================
  // 用户交互事件处理
  // ==========================================================================

  /**
   * @brief 启动预览按钮点击
   *
   * 【异步操作】
   * - 相机操作是异步的
   * - 使用 async/await 处理
   *
   * 【关键修复：保持黑色遮罩直到有新帧】
   * - 不要在这里清除 isStoppingPreview 标志
   * - 让黑色遮罩保持，直到状态真正变为 PREVIEWING
   * - 这样可以避免在新帧到达前显示旧帧
   */
  private async handleStartPreview(): Promise<void> {
    console.info('[Index] Start preview clicked');
    await this.viewModel.startPreview();
  }

  /**
   * @brief 停止预览按钮点击
   *
   * 【异步操作】
   * - 停止预览是异步的
   * - 使用 async/await 处理
   */
  private async handleStopPreview(): Promise<void> {
    console.info('[Index] Stop preview clicked');
    await this.viewModel.stopPreview();
  }

  /**
   * @brief 分辨率选择变化
   *
   * @param preset 新的预设
   */
  private async handleResolutionChange(preset: ResolutionPreset): Promise<void> {
    console.info('[Index] Resolution changed to: ' + preset);
    this.currentPreset = preset;

    // 异步更新分辨率（会自动重启预览）
    await this.viewModel.updateResolution(preset);
  }

  // ==========================================================================
  // UI更新方法
  // ==========================================================================

  /**
   * @brief 从ViewModel更新UI状态
   *
   * 【设计模式】观察者模式
   * - 当ViewModel状态变化时调用
   * - 更新所有@State变量
   * - ArkTS自动重新渲染UI
   *
   * 【新人学习笔记】
   * - 这个方法由ViewModel的回调触发
   * - 更新@State变量会触发UI重新渲染
   * - 这是ArkTS响应式UI的核心机制
   *
   * 【关键修复：通过 opacity 控制 XComponent】
   * - 预览中：XComponent.opacity = 1（可见）
   * - 非预览：XComponent.opacity = 0（完全透明，看不到旧帧）
   * - 这样即使 Surface 有旧帧数据，用户也看不到
   */
  private updateUiFromViewModel(): void {
    const state: CameraUiState = this.viewModel.getState();

    // 更新所有状态变量
    this.statusMessage = state.statusMessage;
    this.isPreviewing = state.isPreviewing;
    this.isReady = state.isReady;
    this.hasError = state.hasError;
    this.errorMessage = state.errorMessage;
    this.resolution = state.resolution;
    this.frameCount = state.frameCount;

    // 【关键修复】根据预览状态控制 XComponent 可见性
    if (state.isPreviewing) {
      // 预览中：XComponent 可见
      this.xComponentOpacity = 1;
    } else {
      // 非预览：XComponent 完全透明（隐藏旧帧）
      this.xComponentOpacity = 0;
    }

    // 如果是首次变为Ready状态，获取当前预设
    if (state.isReady && !this.currentPreset) {
      this.currentPreset = this.viewModel.getCurrentPreset();
    }
  }

  // ==========================================================================
  // UI构建方法
  // ==========================================================================

  /**
   * @brief 构建UI
   *
   * 【新人学习笔记】
   * - "build()"方法：构建UI的方法
   * - 返回UI组件树
   * - 类似于React的render()方法
   *
   * 【全屏架构】
   * - 使用 Stack 作为主容器
   * - XComponent 作为底层全屏背景
   * - 控制面板悬浮在上方
   *
   * 【Android类比】
   * 类似于setContentView()或Compose UI的内容
   */
  build() {
    Stack() {
      // ========================================================================
      // 全屏 XComponent 视频（底层）
      // ========================================================================
      this.buildFullscreenPreview();

      // ========================================================================
      // 悬浮控制面板（上层）
      // ========================================================================
      this.buildOverlayControls();
    }
    .width('100%')
    .height('100%')
    .backgroundColor('#000000')
  }

  // ==========================================================================
  // 子UI组件构建方法
  // ==========================================================================

  /**
   * @brief 构建全屏预览（底层背景）
   *
   * 【全屏架构】
   * - XComponent 填满整个屏幕
   * - 作为 Stack 的底层元素
   * - 控制面板浮动在上方
   *
   * 【关键修复：通过 opacity 控制 XComponent 可见性】
   * - 当不在预览时，XComponent.opacity = 0（完全透明）
   * - 即使 Surface 里有旧帧，用户也看不到
   * - 配合 Stack 的黑色背景，用户看到的是纯黑屏
   * - 这样可以完全避免看到旧帧
   */
  @Builder buildFullscreenPreview() {
    Stack() {
      // XComponent 全屏预览组件
      XComponent({
        id: 'CameraPreviewComponent',
        type: 'surface',
        controller: this.xComponentController
      })
        .onLoad(() => {
          console.info('[Index] XComponent onLoad triggered');
          this.handleXComponentLoad();
        })
        .onDestroy(() => {
          console.info('[Index] XComponent onDestroy triggered');
          this.handleXComponentDestroy();
        })
        .width('100%')
        .height('100%')
        .backgroundColor('#000000')
        .opacity(this.xComponentOpacity)

      // 状态覆盖层（非预览状态时显示）
      if (!this.isPreviewing) {
        // 初始化中
        if (this.isInitializing) {
          Column() {
            Text('正在初始化...')
              .fontSize(24)
              .fontColor('#FFFFFF')
            Text('请稍候')
              .fontSize(18)
              .fontColor('#CCCCCC')
              .margin({ top: 16 })
          }
          .width('100%')
          .height('100%')
          .justifyContent(FlexAlign.Center)
          .backgroundColor('#000000')
        }
        // 错误状态
        else if (this.hasError) {
          Column() {
            Text('预览错误')
              .fontSize(28)
              .fontColor('#F44336')
            Text(this.errorMessage)
              .fontSize(18)
              .fontColor('#FFFFFF')
              .margin({ top: 16 })
              .textAlign(TextAlign.Center)
              .margin({ left: 32, right: 32 })
          }
          .width('100%')
          .height('100%')
          .justifyContent(FlexAlign.Center)
          .backgroundColor('#1A1A1A')
        }
        // 已准备状态
        else if (this.isReady) {
          Column() {
            Text('准备就绪')
              .fontSize(28)
              .fontColor('#4CAF50')
            Text('点击"启动预览"开始')
              .fontSize(18)
              .fontColor('#CCCCCC')
              .margin({ top: 16 })
          }
          .width('100%')
          .height('100%')
          .justifyContent(FlexAlign.Center)
          .backgroundColor('#000000')
        }
      }
    }
    .width('100%')
    .height('100%')
  }

  /**
   * @brief 构建悬浮控制面板（上层覆盖）
   *
   * 【悬浮面板设计】
   * - 控制按钮位于屏幕底部
   * - 半透明背景
   * - 不遮挡主要预览区域
   */
  @Builder buildOverlayControls() {
    Column() {
      // 顶部状态栏（半透明）
      this.buildTopStatusBar();

      Blank();

      // 底部控制面板
      this.buildBottomControlPanel();
    }
    .width('100%')
    .height('100%')
    .justifyContent(FlexAlign.SpaceBetween)
  }

  /**
   * @brief 构建顶部状态栏
   */
  @Builder buildTopStatusBar() {
    Row() {
      // 状态信息
      Column({ space: 4 }) {
        Text(this.statusMessage)
          .fontSize(16)
          .fontColor(this.hasError ? '#F44336' : this.isPreviewing ? '#4CAF50' : '#FF9800')
          .fontWeight(FontWeight.Medium)

        if (this.resolution) {
          Text(`${this.resolution} | 帧数: ${this.frameCount}`)
            .fontSize(12)
            .fontColor('#FFFFFF')
        }
      }
      .alignItems(HorizontalAlign.Start)

      Blank()

      // 分辨率快速切换按钮
      if (this.isReady && !this.isPreviewing) {
        Row({ space: 8 }) {
          Button('VGA')
            .fontSize(12)
            .height(32)
            .onClick(() => this.handleResolutionChange(ResolutionPreset.VGA))
            .backgroundColor(this.currentPreset === ResolutionPreset.VGA ? '#2196F3' : '#40000000')
          Button('HD')
            .fontSize(12)
            .height(32)
            .onClick(() => this.handleResolutionChange(ResolutionPreset.HD))
            .backgroundColor(this.currentPreset === ResolutionPreset.HD ? '#2196F3' : '#40000000')
          Button('FHD')
            .fontSize(12)
            .height(32)
            .onClick(() => this.handleResolutionChange(ResolutionPreset.FULL_HD))
            .backgroundColor(this.currentPreset === ResolutionPreset.FULL_HD ? '#2196F3' : '#40000000')
        }
      }
    }
    .width('100%')
    .padding({ left: 16, right: 16, top: 12, bottom: 12 })
    .backgroundColor('rgba(0, 0, 0, 0.5)')
  }

  /**
   * @brief 构建底部控制面板
   *
   * 【按钮设计】
   * - 简化为单一主按钮，根据状态显示不同功能
   * - 未预览时："启动预览"
   * - 预览中："停止预览"
   */
  @Builder buildBottomControlPanel() {
    Column({ space: 12 }) {
      // 主控制按钮 - 根据状态切换功能
      if (this.isPreviewing) {
        // 预览中：显示停止按钮
        Button('停止预览')
          .onClick(() => this.handleStopPreview())
          .width(160)
          .height(54)
          .fontSize(20)
          .backgroundColor('#F44336')
          .borderRadius(27)
      } else {
        // 未预览：显示启动按钮
        Button(this.isReady ? '启动预览' : '初始化中...')
          .onClick(() => {
            if (this.isReady) {
              this.handleStartPreview();
            }
          })
          .width(160)
          .height(54)
          .fontSize(20)
          .backgroundColor(this.isReady ? '#4CAF50' : '#666666')
          .borderRadius(27)
          .enabled(this.isReady)
          .opacity(this.isReady ? 1.0 : 0.6)
      }

      // 错误提示
      if (this.hasError && this.errorMessage) {
        Text(this.errorMessage)
          .fontSize(14)
          .fontColor('#F44336')
          .padding(8)
          .backgroundColor('rgba(244, 67, 54, 0.2)')
          .borderRadius(8)
          .width('100%')
          .textAlign(TextAlign.Center)
      }
    }
    .width('100%')
    .padding({ left: 24, right: 24, bottom: 32, top: 16 })
    .backgroundColor('rgba(0, 0, 0, 0.6)')
    .borderRadius({ topLeft: 20, topRight: 20 })
  }

}
