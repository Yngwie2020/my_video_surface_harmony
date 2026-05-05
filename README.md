# 鸿蒙相机实时预览应用 - 分层架构实现

## 项目简介

这是一个遵循严格分层架构和 SOLID 设计原则的鸿蒙相机实时预览应用。项目展示了如何在鸿蒙平台实现从手机摄像头实时采集画面并渲染到 XComponent 上的完整功能。

### 核心特性

- **真实相机预览**：使用 `@ohos.multimedia.camera` API 实现真实的手机摄像头预览
- **可扩展架构**：支持一期（手机摄像头）和二期（网络相机）的灵活扩展
- **全屏显示**：视频画面全屏展示，悬浮控制面板
- **依赖注入容器**：使用 DIContainer 管理所有依赖，确保分层架构严格执行
- **状态管理**：完善的预览状态管理和错误处理
- **持久化支持**：用户偏好设置和配置持久化
- **异步操作**：基于 Promise 的异步操作流程

### 技术栈

- **前端**: ArkTS (API 23) + XComponent (surface 类型)
- **相机**: @ohos.multimedia.camera (HarmonyOS Camera API)
- **持久化**: @ohos.data.preferences (轻量级键值对存储)
- **架构**: MVVM + Clean Architecture + 策略模式 + 依赖注入
- **设计原则**: SOLID + 常用设计模式

### Android 开发者快速理解

| Android 概念 | 鸿蒙对应 | 说明 |
|-------------|---------|------|
| Camera2 API | @ohos.multimedia.camera | 相机 API |
| SurfaceView | XComponent (type="surface") | 视频渲染组件 |
| CameraDevice | CameraDevice | 相机设备 |
| CameraCaptureSession | CaptureSession | 捕获会话 |
| PreviewCaptureRequest | PreviewOutput | 预览输出 |
| Activity | UIAbility + @Entry Component | 页面容器 |
| onCreate/onDestroy | aboutToAppear/aboutToDisappear | 生命周期 |
| ViewModel | ViewModel | MVVM 架构组件 |
| Dagger/Hilt | DIContainer | 依赖注入容器 |
| SharedPreferences | preferences | 键值对存储 |
| DataStore/Repository | Repository | 数据仓库模式 |

## 分层架构设计

### 架构图

```
┌─────────────────────────────────────────────────────────────────────────┐
│                            UI层 (ArkTS)                                  │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  Index.ets - 主页面 (@Entry @Component)                         │   │
│  │  - 全屏 Stack 布局 (XComponent + 悬浮控制)                       │   │
│  │  - UI 渲染 (Column, Text, Button, XComponent)                   │   │
│  │  - 用户交互处理 (onClick, onLoad等回调)                          │   │
│  │  - 生命周期管理 (aboutToAppear, aboutToDisappear)                │   │
│  └──────────────────────────────────────────────────────────────────┘   │
│                                    ↓ 调用                                  │
├─────────────────────────────────────────────────────────────────────────┤
│                         ViewModel层 (ArkTS)                              │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  CameraViewModel.ets                                            │   │
│  │  - UI状态管理 (@State变量)                                      │   │
│  │  - 业务逻辑调用                                                  │   │
│  │  - 状态变化监听 (IStateChangeListener)                           │   │
│  │  - 生命周期清理 (onCleared)                                     │   │
│  └──────────────────────────────────────────────────────────────────┘   │
│                                    ↓ 调用                                  │
├─────────────────────────────────────────────────────────────────────────┤
│                        业务逻辑层 (ArkTS)                                 │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  CameraManager.ets (管理器)                                     │   │
│  │  - 协调Service执行                                               │   │
│  │  - 状态变化通知 (观察者模式)                                     │   │
│  │  - Surface生命周期管理                                           │   │
│  │  - 异步操作协调                                                  │   │
│  └──────────────────────────────────────────────────────────────────┘   │
│                                    ↓ 调用                                  │
├─────────────────────────────────────────────────────────────────────────┤
│                         服务层 (ArkTS)                                   │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  CameraService.ets (相机服务)                                   │   │
│  │  - 门面模式，简化相机操作                                         │   │
│  │  - 管理ICameraSource生命周期                                     │   │
│  │  - 转发事件给业务层                                              │   │
│  │  - 实现 ICameraService 接口                                      │   │
│  └──────────────────────────────────────────────────────────────────┘   │
│                                    ↓ 使用                                  │
├─────────────────────────────────────────────────────────────────────────┤
│                    相机数据源抽象层 (ArkTS)                               │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  ICameraSource.ets (相机数据源接口)                             │   │
│  │  - 定义统一的相机操作接口 (策略模式)                              │   │
│  │  - 支持多种实现：手机摄像头、网络相机                             │   │
│  │  - 异步操作：open(), startPreview(), stopPreview()               │   │
│  │  - 事件监听：状态变化、错误事件                                   │   │
│  └──────────────────────────────────────────────────────────────────┘   │
│                                    ↓ 实现                                  │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  PhoneCameraSource.ets (一期：手机摄像头)                        │   │
│  │  - 使用 @ohos.multimedia.camera API                              │   │
│  │  - CameraManager、CameraInput、CaptureSession                    │   │
│  │  - 支持重启预览（创建新的CameraInput）                            │   │
│  └──────────────────────────────────────────────────────────────────┘   │
│                                    ↓ 实现                                  │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  NetworkCameraSource.ets (二期：网络相机 - 预留)                 │   │
│  │  - 连接IP相机                                                    │   │
│  │  - 解析视频流                                                    │   │
│  │  - 渲染到XComponent                                              │   │
│  └──────────────────────────────────────────────────────────────────┘   │
│                                    ↓ 使用                                  │
├─────────────────────────────────────────────────────────────────────────┤
│                    工厂模式层 (ArkTS)                                    │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  ICameraSourceFactory.ets (工厂接口)                             │   │
│  │  - createCameraSource() 创建相机数据源                           │   │
│  │  - getSupportedCameras() 获取支持的相机列表                      │   │
│  └──────────────────────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  PhoneCameraSourceFactory.ets (手机摄像头工厂)                   │   │
│  │  - 创建 PhoneCameraSource 实例                                   │   │
│  └──────────────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────────────┘
                                    ↓ 调用
┌─────────────────────────────────────────────────────────────────────────┐
│                         数据持久化层 (ArkTS)                              │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  ICameraConfigRepository.ets (配置仓库接口)                      │   │
│  │  - saveUserPreferences() 保存用户偏好                            │   │
│  │  - getUserPreferences() 获取用户偏好                              │   │
│  │  - saveCameraConfig() 保存相机配置                               │   │
│  │  - getCameraConfig() 获取相机配置                                 │   │
│  └──────────────────────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  CameraConfigRepository.ets (Preferences 实现)                   │   │
│  │  - 基于 @ohos.data.preferences 实现                              │   │
│  │  - 轻量级键值对存储                                              │   │
│  └──────────────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────────────┘
```

### 依赖注入容器（DI Container）

```
┌─────────────────────────────────────────────────────────────────────────┐
│                      DIContainer.ets (依赖注入容器)                       │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  应用层/组装层 - 唯一可以跨层访问的模块                             │   │
│  │  - 管理所有依赖的创建和生命周期                                    │   │
│  │  - 确保分层架构严格执行                                          │   │
│  │  - 单例模式管理全局对象                                           │   │
│  │                                                                  │   │
│  │  getCameraFactory()         → ICameraSourceFactory                │   │
│  │  getCameraService()         → CameraService (ICameraService)      │   │
│  │  getCameraManager()         → CameraManager                       │   │
│  │  getCameraConfigRepository() → ICameraConfigRepository            │   │
│  │  getCameraViewModel()        → CameraViewModel                   │   │
│  └──────────────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────────────┘
```

### 分层依赖规则

| 层级 | 允许依赖的层 | 不允许依赖 | 说明 |
|------|-------------|-----------|------|
| UI层 | ViewModel层 | 其他所有层 | 通过 DIContainer 获取 ViewModel |
| ViewModel层 | 业务层 | Service、数据源层 | 只调用 Manager 接口 |
| 业务层 | Service接口、数据层 | Service实现类 | 依赖接口而非实现 |
| Service层 | 数据源接口、数据层 | 具体数据源实现 | 依赖接口而非实现 |
| DI容器 | 所有层 | 无 | 唯一可以跨层访问的模块 |

### 数据层

```
┌─────────────────────────────────────────────────────────────────────────┐
│                         数据层 (ArkTS)                                     │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  models目录                                                       │   │
│  │  - CameraConfig.ets (配置数据模型)                               │   │
│  │    * ResolutionPreset: VGA/HD/FULL_HD/UHD_4K                     │   │
│  │    * ConfigPresets: 预设配置                                      │   │
│  │  - PreviewState.ets (状态数据模型)                                │   │
│  │    * PreviewStateType: 状态类型                                   │   │
│  │    * 状态消息、分辨率、帧数等                                      │   │
│  └──────────────────────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────────────────────┐   │
│  │  repositories目录                                                 │   │
│  │  - ICameraConfigRepository.ets (配置仓库接口)                    │   │
│  │  - CameraConfigRepository.ets (Preferences 实现)                 │   │
│  │  - RepositoriesExports.ets (聚合导出)                            │   │
│  └──────────────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────────────┘
```

## 设计原则应用

### 1. 单一职责原则 (SRP)

**应用位置**：
- `Index.ets`: 只负责 UI 渲染和用户交互
- `CameraViewModel.ets`: 只负责 UI 状态管理
- `CameraManager.ets`: 只负责业务逻辑协调
- `CameraService.ets`: 只负责相机生命周期管理
- `PhoneCameraSource.ets`: 只负责手机摄像头操作
- `CameraConfigRepository.ets`: 只负责配置持久化
- `DIContainer.ets`: 只负责依赖注入和对象生命周期

### 2. 开放封闭原则 (OCP)

**应用位置**：
- `ICameraSource` 接口: 对扩展开放，可添加 `NetworkCameraSource`
- `ICameraService` 接口: 对扩展开放，可添加新的服务实现
- `ResolutionPreset` 枚举: 可添加新的分辨率预设
- 不需要修改现有代码即可扩展功能
- 二期切换网络相机，只需修改 DIContainer 的工厂配置

### 3. 里氏替换原则 (LSP)

**应用位置**：
- `PhoneCameraSource` 可透明替换为 `NetworkCameraSource`
- `CameraService` 可替换为任何 `ICameraService` 实现
- 所有接口实现都可互换使用

### 4. 接口隔离原则 (ISP)

**应用位置**：
- `ICameraSource`: 只定义相机操作的必要方法
- `ICameraService`: 只定义服务层的必要方法
- `ICameraSourceFactory`: 只定义工厂方法的必要接口
- `ICameraEventListener`: 只定义事件监听的必要接口
- `ICameraConfigRepository`: 只定义持久化操作的必要接口

### 5. 依赖倒置原则 (DIP)

**应用位置**：
- `CameraService` 依赖 `ICameraSource` 接口
- `CameraManager` 依赖 `ICameraService` 接口
- `CameraViewModel` 依赖 `CameraManager` 接口
- `DIContainer` 统一管理所有依赖注入
- **接口与实现分离**: 所有接口文件独立于实现文件

**关键实现**：
```typescript
// UI 层 - 只依赖 ViewModel 和 DI 容器
import { getCameraViewModel } from '../di/DIContainer';
private viewModel: CameraViewModel = getCameraViewModel();

// ViewModel 层 - 只依赖 Manager 层
import { CameraManager } from '../business/managers/CameraManager';
constructor(manager: CameraManager) { ... }

// Service 层 - 接口独立文件
import { ICameraService } from './services/ICameraService';
export class CameraService implements ICameraService { ... }
```

### 6. 迪米特法则 (LoD)

**应用位置**：
- `Index.ets` 只与 `CameraViewModel` 通信
- `CameraViewModel` 只与 `CameraManager` 通信
- `CameraManager` 只与 `ICameraService` 通信
- 不存在跨层直接依赖

### 7. 设计模式应用

**策略模式**：
- `ICameraSource` 定义相机数据获取策略
- `PhoneCameraSource`、`NetworkCameraSource` 是不同的策略实现

**工厂模式**：
- `ICameraSourceFactory` 定义创建相机数据源的接口
- `PhoneCameraSourceFactory` 实现具体创建逻辑

**仓储模式 (Repository Pattern)**：
- `ICameraConfigRepository` 定义数据访问抽象
- `CameraConfigRepository` 提供具体的数据访问实现

**观察者模式**：
- `ICameraEventListener` 定义事件监听器
- 状态变化和错误事件通过监听器传播

**门面模式**：
- `CameraService` 为复杂的相机子系统提供简单接口

**适配器模式**：
- `CameraViewModel` 将业务状态适配为 UI 状态

**服务定位器模式 + 单例模式**：
- `DIContainer` 作为服务定位器，管理所有单例对象

## 工程目录结构

```
demo/
├── entry/                                    # 应用模块
│   ├── src/main/
│   │   ├── cpp/                              # Native C++ 代码（保留用于扩展）
│   │   │   ├── core/                         # C++ 核心层
│   │   │   ├── renderer/                     # C++ 渲染层
│   │   │   ├── sdk/                          # C++ SDK 层
│   │   │   ├── napi/                         # NAPI 绑定层
│   │   │   ├── types/libentry/               # TypeScript 类型定义
│   │   │   └── CMakeLists.txt                # C++ 构建配置
│   │   ├── ets/                              # ArkTS 代码
│   │   │   ├── pages/                        # UI 层
│   │   │   │   └── Index.ets                 # 主页面（全屏架构）
│   │   │   ├── viewmodel/                    # ViewModel 层
│   │   │   │   └── CameraViewModel.ets       # 视图模型
│   │   │   ├── business/                     # 业务逻辑层
│   │   │   │   └── managers/                 # 管理器
│   │   │   │       └── CameraManager.ets     # 相机管理器
│   │   │   ├── data/                         # 数据层
│   │   │   │   ├── models/                   # 数据模型
│   │   │   │   │   ├── CameraConfig.ets      # 配置模型
│   │   │   │   │   └── PreviewState.ets      # 状态模型
│   │   │   │   └── repositories/             # 数据仓库
│   │   │   │       ├── ICameraConfigRepository.ets  # 仓库接口
│   │   │   │       ├── CameraConfigRepository.ets   # 实现
│   │   │   │       └── RepositoriesExports.ets     # 聚合导出
│   │   │   ├── di/                           # 依赖注入容器
│   │   │   │   └── DIContainer.ets           # DI 容器（应用层）
│   │   │   └── sdk/                          # SDK 接口层
│   │   │       ├── services/                 # 服务接口
│   │   │       │   └── ICameraService.ets    # 相机服务接口
│   │   │       ├── CameraService.ets         # 相机服务实现
│   │   │       └── camera/                   # 相机数据源
│   │   │           ├── core/                 # 核心接口
│   │   │           │   ├── ICameraSource.ets        # 数据源接口
│   │   │           │   └── ICameraSourceFactory.ets # 工厂接口
│   │   │           ├── model/                # 数据模型
│   │   │           │   ├── CameraState.ets          # 状态模型
│   │   │           │   ├── CameraError.ets          # 错误模型
│   │   │           │   ├── CameraEvent.ets          # 事件模型
│   │   │           │   └── CameraDevice.ets         # 设备模型
│   │   │           ├── types/                # 基础类型
│   │   │           │   └── CameraTypes.ets          # 类型定义
│   │   │           ├── CameraExports.ets            # 聚合导出
│   │   │           └── PhoneCameraSource.ets        # 手机摄像头实现
│   │   ├── resources/                        # 资源文件
│   │   └── module.json5                      # 模块配置
│   └── build-profile.json5                   # 模块构建配置
├── oh-package.json5                          # 项目依赖配置
├── build-profile.json5                       # 项目构建配置
└── README.md                                 # 本文档
```

### 按依赖层次组织的相机模块

```
sdk/camera/
├── types/              # 基础类型（无依赖）
│   └── CameraTypes.ets
├── model/              # 数据模型（只依赖 types）
│   ├── CameraState.ets
│   ├── CameraError.ets
│   ├── CameraEvent.ets
│   └── CameraDevice.ets
├── core/               # 核心接口（依赖 model）
│   ├── ICameraSource.ets
│   └── ICameraSourceFactory.ets
├── CameraExports.ets   # 聚合导出
└── PhoneCameraSource.ets  # 实现（依赖 core）
```

## UI 设计

### 全屏预览架构

```
┌─────────────────────────────────────────────┐
│                 Stack (全屏)                 │
│  ┌───────────────────────────────────────┐  │
│  │   XComponent (底层 - 全屏视频)         │  │
│  │   - type="surface"                     │  │
│  │   - id: CameraPreviewComponent         │  │
│  │   - 实时渲染相机画面                   │  │
│  └───────────────────────────────────────┘  │
│  ┌───────────────────────────────────────┐  │
│  │   悬浮控制面板 (上层)                   │  │
│  │  ┌─────────────────────────────────┐  │  │
│  │  │ 顶部状态栏 (半透明)              │  │
│  │  │ - 状态消息                       │  │
│  │  │ - 分辨率 | 帧数                  │  │
│  │  │ - 分辨率快速切换按钮             │  │
│  │  └─────────────────────────────────┘  │  │
│  │  ┌─────────────────────────────────┐  │
│  │  │ 底部控制面板 (半透明)            │  │
│  │  │ - 启动预览 / 停止预览按钮        │  │
│  │  │ - 错误提示                       │  │
│  │  └─────────────────────────────────┘  │  │
│  └───────────────────────────────────────┘  │
└─────────────────────────────────────────────┘
```

### 按钮设计

| 状态 | 主按钮 | 功能 |
|------|--------|------|
| 未预览 | "启动预览" (绿色) | 打开摄像头并开始预览 |
| 预览中 | "停止预览" (红色) | 停止预览并关闭摄像头 |

**设计说明**：采用单一主按钮设计，根据状态自动切换功能，避免用户操作混淆。

### 状态覆盖层

- **初始化中**: 显示"正在初始化..."提示
- **错误状态**: 显示错误信息
- **准备就绪**: 显示"准备就绪，点击启动预览"
- **预览中**: 无覆盖层，直接显示视频

## 使用说明

### 环境要求

- DevEco Studio 6.1 或兼容版本
- OpenHarmony SDK API 23
- 支持相机的鸿蒙设备或模拟器

### 构建步骤

```bash
# 1. 使用 DevEco Studio 打开项目
# 2. 同步项目配置
# 3. 连接鸿蒙设备或模拟器
# 4. 点击运行按钮
```

### 功能说明

1. **启动预览**: 点击"启动预览"按钮，打开摄像头并显示实时画面
2. **停止预览**: 点击"停止预览"按钮关闭摄像头
3. **切换分辨率**: 在顶部状态栏点击 VGA/HD/FHD 按钮切换分辨率
4. **重新启动**: 停止后可以重新启动预览（会创建新的 CameraInput）
5. **配置持久化**: 用户的偏好设置和配置会自动保存

### 分辨率支持

- **VGA**: 640 x 480
- **HD**: 1280 x 720
- **Full HD**: 1920 x 1080
- **4K**: 3840 x 2160

## 二期扩展：网络相机

### 预留接口

项目已预留 `NetworkCameraSource` 扩展点，实现网络相机支持：

```typescript
// 二期实现示例
export class NetworkCameraSource implements ICameraSource {
  private ip: string;
  private port: number;

  async open(): Promise<boolean> {
    // 连接到网络相机
    // 建立视频流接收
  }

  async startPreview(config: CameraConfig): Promise<boolean> {
    // 开始接收视频流
    // 解码并渲染到 XComponent
  }
}
```

### 扩展步骤

只需修改 `DIContainer.ets` 中的工厂配置：

```typescript
// DIContainer.ets
getCameraFactory(): ICameraSourceFactory {
  if (!this.cameraFactory) {
    // 二期：切换到网络相机
    this.cameraFactory = createNetworkCameraSourceFactory('192.168.1.100', 8080);
  }
  return this.cameraFactory;
}
```

UI 层和其他业务层代码完全不需要修改。

## 技术要点

### CameraInput 生命周期管理

**问题**: HarmonyOS 的 `CameraInput` 对象在调用 `close()` 后会被销毁，不能重新 `open()`。

**解决方案**: 每次停止预览后重新启动时，创建新的 `CameraInput` 实例：

```typescript
// PhoneCameraSource.ets
async startPreview(config: CameraConfig): Promise<boolean> {
  if (!this.cameraInputOpened) {
    // 【关键】创建全新的 CameraInput 实例
    this.cameraInput = this.cameraManager.createCameraInput(this.currentCameraDevice);
    await this.cameraInput.open();
    this.cameraInputOpened = true;
  }
  // ... 继续创建 CaptureSession
}
```

### 预览格式

- **正确格式**: `CAMERA_FORMAT_YUV_420_SP` (format: 1003)
- **错误格式**: `CAMERA_FORMAT_JPEG` (format: 2000) - 不支持预览

### 依赖注入最佳实践

**为什么需要 DI 容器？**

1. **确保分层架构**: 防止跨层依赖，UI 层只通过容器获取 ViewModel
2. **单一修改点**: 切换数据源只需修改容器配置
3. **便于测试**: 可以注入 Mock 对象进行单元测试
4. **生命周期管理**: 统一管理所有单例对象的创建和销毁

**使用方式**:

```typescript
// UI 层 - 简洁明了
import { getCameraViewModel } from '../di/DIContainer';
private viewModel: CameraViewModel = getCameraViewModel();
```

### 状态管理

使用枚举定义相机状态：

```typescript
export enum CameraState {
  IDLE = 'idle',
  OPENING = 'opening',
  OPENED = 'opened',
  STARTING_PREVIEW = 'starting_preview',
  PREVIEWING = 'previewing',
  STOPPING_PREVIEW = 'stopping_preview',
  CLOSING = 'closing',
  ERROR = 'error'
}
```

### 数据持久化

使用 Preferences API 进行轻量级键值对存储：

```typescript
// 保存用户偏好
await repository.saveUserPreferences({
  preferredCameraPosition: 'back',
  defaultResolutionPreset: 'hd',
  defaultFps: 30,
  enableHardwareAcceleration: true,
  bufferCount: 3
});

// 读取用户偏好
const prefs = await repository.getUserPreferences();
```

## 架构演进历史

### v1 → v2 升级

| 变更项 | v1 (已废弃) | v2 (当前) |
|-------|------------|----------|
| 数据源 | C++ NAPI (libentry.so) | HarmonyOS Camera API |
| 接口文件 | CameraSdkWrapper.ets | ICameraService.ets (独立) |
| 用例层 | Start/StopCameraPreviewUseCase | CameraManager (集成) |
| 持久化 | 无 | CameraConfigRepository |

### DIP 修复

| 问题 | 修复前 | 修复后 |
|-----|-------|-------|
| 接口位置 | 接口和实现在同一文件 | 接口独立文件 |
| 聚合导出 | ICameraSource.ets (重名) | CameraExports.ets |
| repositories | index.ets (重名) | RepositoriesExports.ets |

## 参考资源

- [HarmonyOS Camera API](https://developer.huawei.com/consumer/cn/doc/harmonyos-references-V5/camera-V5)
- [XComponent 组件文档](https://developer.huawei.com/consumer/cn/doc/harmonyos-references-V5/ts-basic-components-xcomponent-V5)
- [Preferences API](https://developer.huawei.com/consumer/cn/doc/harmonyos-references-V5/js-apis-data-preferences-V5)
- [Clean Architecture](https://blog.cleancoder.com/uncle-bob/2012/08/13/the-clean-architecture.html)
- [SOLID 原则](https://en.wikipedia.org/wiki/SOLID)
- [依赖注入模式](https://en.wikipedia.org/wiki/Dependency_injection)
