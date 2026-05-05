# DevEco Studio 同步问题解决指南

## 已修复的问题

### 1. 添加了缺失的 AppScope 目录
- `AppScope/app.json5` - 应用配置
- `AppScope/oh-package.json5` - 依赖配置
- `AppScope/resources/` - 应用级资源

### 2. 添加了缺失的 hvigor 配置
- `hvigor/hvigor-config.json5` - 构建工具配置

### 3. 修复了 C++ 日志 API
- 替换 `<logger.h>` 为 `<hilog/log.h>`
- 添加 `LOG_DOMAIN` 定义
- 更新所有 `OH_LOG_Print` 调用
- 在 CMakeLists.txt 中添加 `hilog` 库链接

### 4. 修复了 Native Window API
- 添加 `Region` 结构体定义
- 添加 `HW_USAGE_*` 常量定义
- 正确初始化 Region 参数

---

## 仍然无法同步？请尝试以下步骤：

### 步骤 1: 清理并重新同步
```bash
# 在项目根目录执行
rm -rf .idea
rm -rf oh_modules
rm -rf entry/oh_modules
rm -f oh-package-lock.json5
rm -f entry/oh-package-lock.json5
```

然后在 DevEco Studio 中：
1. 点击 `File` -> `Invalidate Caches...`
2. 选择 `Invalidate and Restart`
3. 重启后点击 `Sync Now`

### 步骤 2: 检查 SDK 配置
DevEco Studio 需要 `local.properties` 文件（通常自动生成）：
```properties
sdk.dir=/path/to/your/harmonyos/sdk
```

如果不存在，手动创建该文件。

### 步骤 3: 执行依赖安装
在 DevEco Studio 终端中执行：
```bash
ohpm install
```

### 步骤 4: 检查 DevEco Studio 版本
确保使用 DevEco Studio 4.0+，并且安装了 API 11+ SDK。

### 步骤 5: 查看详细错误信息
1. 打开 `Build` -> `Build Log`
2. 查看具体错误信息
3. 常见错误：
   - "SDK not found" -> 检查 SDK 路径
   - "NAPI error" -> 检查 CMakeLists.txt 配置
   - "Module not found" -> 检查 oh-package.json5

---

## 完整的项目结构检查

```
demo/
├── AppScope/                         # ✓ 必需
│   ├── app.json5                     # 应用配置
│   ├── oh-package.json5              # 依赖配置
│   └── resources/                    # 应用级资源
├── entry/                            # ✓ 必需
│   ├── src/main/
│   │   ├── cpp/                      # Native C++ 代码
│   │   │   ├── CMakeLists.txt        # ✓ 必需
│   │   │   ├── napi_init.cpp
│   │   │   ├── camera_renderer.cpp/h
│   │   │   └── types/libentry/
│   │   │       └── index.d.ts        # TypeScript 定义
│   │   ├── ets/                      # ArkTS 代码
│   │   │   ├── entryability/
│   │   │   │   └── EntryAbility.ets  # ✓ 必需
│   │   │   └── pages/
│   │   │       ├── Index.ets         # 主页面
│   │   │       └── CameraNapi.ets
│   │   ├── resources/                # 模块资源
│   │   └── module.json5              # ✓ 必需
│   ├── build-profile.json5           # ✓ 必需
│   └── oh-package.json5              # ✓ 必需
├── hvigor/                           # ✓ 必需
│   └── hvigor-config.json5           # 构建配置
├── build-profile.json5               # ✓ 必需
├── oh-package.json5                  # ✓ 必需
└── hvigorfile.ts                     # ✓ 必需
```

---

## 常见编译错误及解决方案

### 错误: "Cannot find native_window/external_window.h"
**解决方案**: 确保 CMakeLists.txt 中链接了 `native_window` 库

### 错误: "undefined reference to OH_LOG_Print"
**解决方案**: 确保 CMakeLists.txt 中链接了 `hilog` 库

### 错误: "NAPI module not found"
**解决方案**: 检查 napi_init.cpp 中的模块名称与 oh-package.json5 是否匹配

### 错误: "XComponent type error"
**解决方案**: 确保 Index.ets 中 XComponent 的 type="surface"

---

## 如果问题仍然存在

请提供以下信息以便进一步诊断：
1. DevEco Studio 版本
2. 鸿蒙 SDK 版本
3. 完整的错误日志（Build Log）
4. 操作系统版本
