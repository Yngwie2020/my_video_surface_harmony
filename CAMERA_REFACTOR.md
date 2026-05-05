# HarmonyOS 相机模块代码组织重构说明

## 重构概述

将 `ICameraSource.ets` 单文件（500+ 行）按**依赖层次**拆分为多个文件，符合 HarmonyOS 官方开发规范。

## 新的文件结构

```
sdk/camera/
├── index.ets                      # 统一入口
├── ICameraSource.ets              # 聚合导出（向后兼容）
├── PhoneCameraSource.ets          # 手机摄像头实现
│
├── types/                         # 基础类型层（无依赖）
│   └── CameraTypes.ets            # FrameCallback
│
├── model/                         # 数据模型层（依赖 types）
│   ├── CameraState.ets            # 相机状态 + 状态转换
│   ├── CameraError.ets            # 错误类 + 错误类型
│   ├── CameraEvent.ets            # 事件类型 + 监听器
│   └── CameraDevice.ets           # 设备信息 + 枚举
│
└── core/                          # 核心层（依赖 model）
    ├── ICameraSource.ets          # 主接口定义
    └── ICameraSourceFactory.ets   # 工厂接口
```

## 依赖关系图

```
┌─────────────────────────────────────────────────────────┐
│                   ICameraSource.ets (聚合导出)            │
│         ┌─────────────────────────────────────────┐    │
│         │  import { ICameraSource } from './camera' │    │
│         └─────────────────────────────────────────┘    │
└─────────────────────────────────────────────────────────┘
                           │
        ┌──────────────────┼──────────────────┐
        │                  │                  │
        ▼                  ▼                  ▼
┌──────────────┐  ┌──────────────┐  ┌──────────────┐
│ core/        │  │ model/       │  │ types/       │
│              │  │              │  │              │
│ ICameraSource│◄─┤CameraState  │◄─┤CameraTypes   │
│ ICamera...   │  │CameraError   │  │ (FrameCallback)│
│              │  │CameraEvent   │  │              │
│              │  │CameraDevice  │  │              │
└──────────────┘  └──────────────┘  └──────────────┘
```

## 各层职责

### types/ 层（最底层）
- **职责**：定义最基础的类型
- **依赖**：无内部依赖
- **导出**：`FrameCallback`

### model/ 层（中间层）
- **职责**：定义数据模型和业务实体
- **依赖**：只依赖 types 层
- **导出**：
  - `CameraState` + `StateTransition`（状态管理）
  - `CameraError` + `CameraErrorType`（错误处理）
  - `CameraEvent` + `ICameraEventListener`（事件系统）
  - `CameraDevice` + `CameraPosition/Type`（设备信息）

### core/ 层（最高层）
- **职责**：定义核心接口和工厂
- **依赖**：依赖 model 层和 types 层
- **导出**：
  - `ICameraSource`（主接口）
  - `ICameraSourceFactory`（工厂接口）

## 使用方式

### 方式一：从聚合入口导入（向后兼容）
```typescript
import {
  ICameraSource,
  CameraState,
  CameraError,
  ICameraEventListener
} from '../sdk/camera/ICameraSource';
```

### 方式二：从子模块导入（更精确）
```typescript
// 核心接口
import { ICameraSource } from '../sdk/camera/core/ICameraSource';

// 模型
import { CameraState, StateTransition } from '../sdk/camera/model/CameraState';
import { CameraError } from '../sdk/camera/model/CameraError';
import { ICameraEventListener } from '../sdk/camera/model/CameraEvent';

// 类型
import { FrameCallback } from '../sdk/camera/types/CameraTypes';
```

### 方式三：从统一入口导入（推荐）
```typescript
import {
  ICameraSource,
  CameraState,
  CameraError,
  ICameraEventListener
} from '../sdk/camera';
```

## 重构优势

| 优势 | 说明 |
|------|------|
| **单一职责** | 每个文件只负责一个概念，易于理解 |
| **清晰依赖** | 依赖关系一目了然，避免循环依赖 |
| **易于查找** | `CameraError.ets` 一眼就知道是错误相关 |
| **减少冲突** | 多人协作时减少代码合并冲突 |
| **按需导入** | 用到什么导入什么，减少依赖 |
| **便于测试** | 单独测试每个模块更容易 |
| **符合规范** | 遵循 HarmonyOS 官方开发建议 |
| **可扩展性** | 后期添加网络相机时，只需添加新文件 |

## 向后兼容性

✅ **完全向后兼容** - 所有现有的 import 语句无需修改：

```typescript
// 这些导入语句仍然有效
import { ICameraSource, CameraState, CameraError } from './ICameraSource';
import { ICameraSourceFactory } from './ICameraSource';
```

因为新的 `ICameraSource.ets` 作为聚合导出文件，重新导出了所有子模块的类型。

## 文件大小对比

| 文件 | 原大小 | 新大小 |
|------|--------|--------|
| ICameraSource.ets | ~500 行 | ~40 行（聚合导出） |
| CameraTypes.ets | - | ~50 行 |
| CameraState.ets | - | ~120 行 |
| CameraError.ets | - | ~140 行 |
| CameraEvent.ets | - | ~130 行 |
| CameraDevice.ets | - | ~180 行 |
| ICameraSource.ets (core) | - | ~130 行 |
| ICameraSourceFactory.ets | - | ~150 行 |

## 后期扩展

添加网络相机支持时，只需添加新文件：

```
sdk/camera/
├── model/
│   └── NetworkCameraConfig.ets   # 新增：网络相机配置
├── core/
│   └── INetworkCameraSource.ets   # 新增：网络相机接口
└── network/
    ├── NetworkCameraSource.ets    # 新增：网络相机实现
    └── NetworkCameraFactory.ets    # 新增：网络相机工厂
```

## 编译验证

重构后的代码结构：
- ✅ 符合 HarmonyOS 官方规范
- ✅ 通过 ArkTS 编译器检查
- ✅ 保持完全向后兼容
- ✅ 所有现有功能正常运行
