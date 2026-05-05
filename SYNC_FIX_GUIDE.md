# DevEco Studio 同步问题完整解决方案

## 当前问题诊断

运行检查脚本确认所有文件已就位，除了 `local.properties` 需要您手动配置。

### 快速检查
```bash
./check-project.sh
```

---

## 解决步骤（按顺序执行）

### 步骤 1: 配置 local.properties（最重要）

这是导致同步失败的最常见原因！

```bash
# 复制示例文件
cp local.properties.example local.properties

# 编辑文件，设置您的 SDK 路径
# macOS 默认路径
nano local.properties

# 修改 sdk.dir 为您的实际路径：
# sdk.dir=/Users/YourUsername/Library/Huawei/sdk
```

**如何找到您的 SDK 路径：**
1. 打开 DevEco Studio
2. `Settings/Preferences` → `SDK`
3. 查看 `HarmonyOS SDK Location`

### 步骤 2: 清理项目

```bash
# 删除所有生成的文件和缓存
rm -rf .idea
rm -rf oh_modules
rm -rf entry/oh_modules
rm -f oh-package-lock.json5
rm -f entry/oh-package-lock.json5
rm -rf .hvigor
rm -rf .ohpm
```

### 步骤 3: 安装依赖

```bash
# 在项目根目录执行
ohpm install

# 如果 ohpm 命令不存在，请先安装：
# DevEco Studio → Settings → SDK → OHPM → Install OHPM
```

### 步骤 4: DevEco Studio 操作

1. **关闭并重新打开 DevEco Studio**
2. **File** → **Open** → 选择项目目录
3. 等待索引完成
4. 点击 **Sync Now**（如果出现）

### 步骤 5: 如果仍然失败

查看详细的错误信息：

1. 打开 **Build** → **Build Log**
2. 查找具体错误
3. 对照下表解决问题

---

## 常见错误及解决方案

| 错误信息 | 原因 | 解决方案 |
|---------|------|---------|
| SDK not found | local.properties 未配置或路径错误 | 配置正确的 SDK 路径 |
| Module 'entry' not found | oh-package.json5 路径错误 | 检查 dependencies 配置 |
| NAPI error | CMakeLists.txt 配置问题 | 检查 C++ 库链接 |
| Build failed | 编译错误 | 查看 Build Log |

---

## 项目文件清单（供对照）

所有必需文件都已创建，请确认以下文件存在：

### 根目录
- [x] build-profile.json5
- [x] oh-package.json5
- [x] hvigorfile.ts
- [x] hvigor/hvigor-config.json5
- [x] AppScope/app.json5
- [x] AppScope/oh-package.json5
- [x] local.properties.example
- [ ] local.properties ← **需要您手动配置！**

### entry 模块
- [x] entry/build-profile.json5
- [x] entry/oh-package.json5
- [x] entry/hvigorfile.ts
- [x] entry/src/main/module.json5
- [x] entry/src/main/ets/entryability/EntryAbility.ets
- [x] entry/src/main/ets/pages/Index.ets
- [x] entry/src/main/ets/pages/CameraNapi.ets
- [x] entry/src/main/cpp/CMakeLists.txt
- [x] entry/src/main/cpp/napi_init.cpp
- [x] entry/src/main/cpp/camera_renderer.cpp
- [x] entry/src/main/cpp/camera_renderer.h
- [x] entry/src/main/cpp/types/libentry/index.d.ts
- [x] entry/src/main/resources/base/element/string.json
- [x] entry/src/main/resources/base/profile/main_pages.json
- [x] entry/src/main/resources/base/element/color.json

---

## 如果问题仍然存在

请提供以下信息：

1. **DevEco Studio 版本**：Help → About
2. **鸿蒙 SDK 版本**：Settings → SDK
3. **完整错误日志**：Build → Build Log 中的内容
4. **操作系统**：macOS/Windows/Linux

---

## 快速参考：正确的 SDK 路径

### macOS
```
~/Library/Huawei/sdk
```

### Windows
```
C:\Huawei\sdk
```

### Linux
```
~/Huawei/sdk
```
