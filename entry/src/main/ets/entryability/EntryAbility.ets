/*
 * EntryAbility.ets
 *
 * ============================================================================
 * 【Android NDK 类比：Ability vs Activity】
 * ============================================================================
 *
 * 这个文件是鸿蒙 App 的 Ability 入口，完全类比于 Android 的 Activity：
 *
 * ┌─────────────────────────────────────────────────────────────────────┐
 * │                        Android 架构                                  │
 * ├─────────────────────────────────────────────────────────────────────┤
 * │  Activity (Java/Kotlin)                                              │
 * │  ├── onCreate():           Activity 创建，初始化                    │
 * │  ├── onStart():            Activity 可见                            │
 * │  ├── onResume():           Activity 获得焦点，可交互                │
 * │  ├── onPause():            Activity 失去焦点                        │
 * │  ├── onStop():             Activity 不可见                          │
 * │  └── onDestroy():          Activity 销毁                            │
 * └─────────────────────────────────────────────────────────────────────┘
 *
 * ┌─────────────────────────────────────────────────────────────────────┐
 * │                        鸿蒙架构 (ArkTS)                              │
 * ├─────────────────────────────────────────────────────────────────────┤
 * │  UIAbility                                                          │
 * │  ├── onCreate():          Ability 创建，初始化                     │
 * │  ├── onForeground():       Ability 切换到前台                       │
 * │  ├── onBackground():       Ability 切换到后台                       │
 * │  ├── onReady():            Ability 准备就绪                         │
 * │  └── onDestroy():          Ability 销毁                             │
 * └─────────────────────────────────────────────────────────────────────┘
 *
 * ============================================================================
 * 【关键概念对比】
 * ============================================================================
 *
 * Android           |  鸿蒙 (HarmonyOS)   |  说明
 * ------------------|---------------------|--------------------------
 * Activity          |  UIAbility          |  UI 容器，页面管理器
 * Intent            |  Want               |  组件间通信载体
 * Manifest.xml      |  module.json5       |  应用配置文件
 * Application       |  AbilityStage       |  应用级生命周期管理
 * Activity lifecycle | UIAbility lifecycle |  生命周期回调
 *
 * ============================================================================
 * 【生命周期对比】
 * ============================================================================
 *
 * Android Activity          |  鸿蒙 UIAbility          |  说明
 * --------------------------|------------------------|--------------------------
 * onCreate()               |  onCreate(), onReady() |  初始化
 * onStart()                |  onForeground()        |  变为可见
 * onResume()               |  (onReady 后默认)      |  获得焦点
 * onPause()                |  onBackground()        |  失去焦点
 * onStop()                 |  onBackground()        |  变为不可见
 * onDestroy()              |  onDestroy()           |  销毁
 *
 * ============================================================================
 */

import { AbilityConstant, UIAbility, Want } from '@kit.AbilityKit';
import { window } from '@kit.ArkUI';

/**
 * ============================================================================
 * EntryAbility - 应用入口 Ability
 * ============================================================================
 *
 * 【职责说明】
 * 1. 作为应用的入口点
 * 2. 管理窗口生命周期
 * 3. 配置窗口属性（全屏、方向等）
 *
 * 【Android 类比】相当于 Android 项目的 MainActivity
 *
 * ============================================================================
 */
export default class EntryAbility extends UIAbility {
  /**
   * ============================================================================
   * onCreate - Ability 创建回调
   * ============================================================================
   *
   * 【调用时机】
   * - 应用首次启动时
   * - 系统创建 Ability 实例时
   *
   * 【Android 类比】等同于 Activity.onCreate()
   *
   * 【最佳实践】
   * - 初始化应用级资源
   * - 解析 Want 参数（类似 Android 的 Intent）
   * - 不要在这里进行耗时操作
   *
   * @param want 启动参数，包含启动方式、传递的数据等
   * @param launchType 启动类型（singleton、standard 等）
   * @param launchParams 启动参数
   */
  onCreate(want: Want, launchParam: AbilityConstant.LaunchParam): void {
    console.info('[EntryAbility] onCreate called');
    console.info('[EntryAbility] Want params:', JSON.stringify(want.parameters));

    // ============================================================================
    // 【Android 类比】解析 Intent 参数
    // ============================================================================
    // Android:
    // -------
    // Intent intent = getIntent();
    // String extra = intent.getStringExtra("key");
    //
    // 鸿蒙:
    // -----
    // const params = want.params;
    // const value = params["key"];
    //
    if (want && want.parameters) {
      console.info('[EntryAbility] Launch params:', JSON.stringify(want.parameters));
    }
  }

  /**
   * ============================================================================
   * onDestroy - Ability 销毁回调
   * ============================================================================
   *
   * 【调用时机】
   * - 用户返回退出应用时
   * - 系统资源不足回收时
   * - 调用 terminateSelf() 时
   *
   * 【Android 类比】等同于 Activity.onDestroy()
   *
   * 【最佳实践】
   * - 释放所有资源
   * - 停止后台任务
   * - 保存持久化数据
   */
  onDestroy(): void {
    console.info('[EntryAbility] onDestroy called');

    // ============================================================================
    // 【资源清理清单】
    // ============================================================================
    // - 停止所有渲染线程
    // - 释放 Native 资源（OHNativeWindow 等）
    // - 关闭文件句柄
    // - 取消网络请求
    // - 释放数据库连接
  }

  /**
   * ============================================================================
   * onForeground - 切换到前台
   * ============================================================================
   *
   * 【调用时机】
   * - 从后台返回前台时
   * - 首次启动后（onReady 之后）
   *
   * 【Android 类比】等同于 Activity.onStart() + onResume()
   *
   * 【典型操作】
   * - 恢复动画
   * - 重新获取焦点
   * - 继续播放媒体
   */
  onForeground(): void {
    console.info('[EntryAbility] onForeground called');

    // ============================================================================
    // 【Android 类比】处理从后台返回
    // ============================================================================
    // Android:
    // -------
    // @Override
    // protected void onResume() {
    //     super.onResume();
    //     // 恢复动画、重新获取传感器数据等
    // }
    //
    // 鸿蒙:
    // -----
    // onForeground(): void {
    //     // 恢复动画、重新获取传感器数据等
    // }
  }

  /**
   * ============================================================================
   * onBackground - 切换到后台
   * ============================================================================
   *
   * 【调用时机】
   * - 用户按下 Home 键
   * - 切换到其他应用
   * - 来电中断
   *
   * 【Android 类比】等同于 Activity.onPause() + onStop()
   *
   * 【典型操作】
   * - 暂停动画
   * - 释放焦点
   * - 暂停媒体播放
   * - 保存临时状态
   */
  onBackground(): void {
    console.info('[EntryAbility] onBackground called');

    // ============================================================================
    // 【Android 类比】处理切换到后台
    // ============================================================================
    // Android:
    // -------
    // @Override
    // protected void onPause() {
    //     super.onPause();
    //     // 暂停动画、释放相机等
    // }
    //
    // 鸿蒙:
    // -----
    // onBackground(): void {
    //     // 暂停动画、释放相机等
    // }
  }

  /**
   * ============================================================================
   * onReady - 准备就绪
   * ============================================================================
   *
   * 【调用时机】
   * - onCreate 之后，窗口已创建完成
   * - 可以安全地操作窗口
   *
   * 【Android 类比】类似于 onCreate 后 setContentView 完成的时机
   *
   * 【典型操作】
   * - 设置窗口属性（全屏、沉浸式等）
   * - 获取窗口尺寸
   * - 配置输入法
   */
  onReady(): void {
    console.info('[EntryAbility] onReady called');

    // ============================================================================
    // 【窗口配置】设置窗口为全屏模式
    // ============================================================================
    // 【Android 类比】设置 Activity 为全屏：
    //
    // Android:
    // -------
    // // 方式 1: 主题设置
    // <style name="FullScreenTheme" parent="Theme.AppCompat.Light.NoActionBar">
    //     <item name="android:windowFullscreen">true</item>
    // </style>
    //
    // // 方式 2: 代码设置
    // @Override
    // protected void onCreate(Bundle savedInstanceState) {
    //     super.onCreate(savedInstanceState);
    //     getWindow().setFlags(
    //         WindowManager.LayoutParams.FLAG_FULLSCREEN,
    //         WindowManager.LayoutParams.FLAG_FULLSCREEN
    //     );
    // }
    //
    // 鸿蒙:
    // -----
    // 通过 window 模块设置窗口属性
    //
    console.info('[EntryAbility] Window stage ready');
  }

  /**
   * ============================================================================
   * onWindowStageCreate - 窗口阶段创建
   * ============================================================================
   *
   * 【调用时机】
   * - 在 onCreate 之后
   * - 窗口对象已创建，可以加载页面
   *
   * 【Android 类比】类似于 setContentView() 之前的时机
   *
   * 【重要操作】
   * 必须调用 windowStage.loadContent() 加载页面
   */
  onWindowStageCreate(windowStage: window.WindowStage): void {
    console.info('[EntryAbility] onWindowStageCreate called');

    // ============================================================================
    // 【核心操作】加载主页面
    // ============================================================================
    // 【Android 类比】类似于 setContentView(R.layout.activity_main)
    //
    // Android:
    // -------
    // setContentView(R.layout.activity_main);
    //
    // 鸿蒙:
    // -----
    // windowStage.loadContent('pages/Index', (err, data) => {
    //     if (err.code) {
    //         console.error('Failed to load content:', JSON.stringify(err));
    //         return;
    //     }
    //     console.info('Load content succeeded');
    // });
    //
    // ============================================================================
    // 【页面路径说明】
    // ============================================================================
    // - 'pages/Index' 对应 entry/src/main/ets/pages/Index.ets
    // - 路径相对于 src/main/ets 目录
    // - 不需要包含 .ets 扩展名
    // - 首字母可以小写（系统会自动处理）
    //
    windowStage.loadContent('pages/Index', (err, data) => {
      if (err.code) {
        console.error('[EntryAbility] Failed to load content. Code:', err.code,
                     'Message:', err.message);
        return;
      }
      console.info('[EntryAbility] Load content succeeded');
    });

    // ============================================================================
    // 【窗口配置选项】
    // ============================================================================
    // 1. 设置窗口布局模式
    //    windowStage.setWindowLayoutFullScreen(true);  // 全屏布局
    //
    // 2. 设置窗口亮度
    //    windowStage.getMainWindow().then(win => {
    //        win.setBrightness(0.5);  // 0.0 - 1.0
    //    });
    //
    // 3. 设置屏幕方向
    //    (需要在 module.json5 中配置)
    //
  }

  /**
   * ============================================================================
   * onWindowStageDestroy - 窗口阶段销毁
   * ============================================================================
   *
   * 【调用时机】
   * - Ability 销毁时
   * - 窗口被系统回收时
   *
   * 【Android 类比】类似于 Activity 销毁前的清理
   */
  onWindowStageDestroy(): void {
    console.info('[EntryAbility] onWindowStageDestroy called');

    // ============================================================================
    // 【清理操作】
    // ============================================================================
    // - 停止所有动画
    // - 释放窗口相关资源
    // - 取消窗口相关回调
  }

  /**
   * ============================================================================
   * onNewWant - 处理新的 Want
   * ============================================================================
   *
   * 【调用时机】
   * - Ability 已存在，收到新的启动请求时
   * - singleInstance 启动模式的典型场景
   *
   * 【Android 类比】等同于 Activity.onNewIntent()
   *
   * 【典型应用】
   * - 处理通知点击
   * - 处理应用间跳转
   * - 处理深链接
   */
  onNewWant(want: Want, launchParam: AbilityConstant.LaunchParam): void {
    console.info('[EntryAbility] onNewWant called');
    console.info('[EntryAbility] New want params:', JSON.stringify(want.parameters));

    // ============================================================================
    // 【Android 类比】
    // ============================================================================
    // Android:
    // -------
    // @Override
    // protected void onNewIntent(Intent intent) {
    //     super.onNewIntent(intent);
    //     String action = intent.getAction();
    //     Uri data = intent.getData();
    //     // 处理新的 Intent
    // }
    //
    // 鸿蒙:
    // -----
    // onNewWant(want: Want, launchParams: Record<string, Object>): void {
    //     const action = want.action;
    //     const uri = want.uri;
    //     // 处理新的 Want
    // }
  }
}
