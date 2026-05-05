# 完整清理和重启步骤

## 步骤 1: 关闭 DevEco Studio

完全关闭 DevEco Studio（不只是关闭项目窗口）

## 步骤 2: 手动清理缓存

```bash
cd /Users/yngwiepang/workspace/projection/harmony/demo

# 删除所有缓存
rm -rf .idea
rm -rf oh_modules
rm -rf entry/oh_modules  
rm -rf .hvigor
rm -rf .ohpm
rm -rf build
rm -rf entry/build

# 删除锁文件
rm -f oh-package-lock.json5
rm -f entry/oh-package-lock.json5
```

## 步骤 3: 验证配置文件

运行检查脚本：
```bash
./check-project.sh
```

## 步骤 4: 重新打开 DevEco Studio

1. 启动 DevEco Studio
2. File → Open → 选择项目目录
3. 等待项目加载完成

## 步骤 5: 检查 SDK 配置

1. 打开 Settings → SDK
2. 确认 HarmonyOS SDK 已安装（API 11+）
3. 记下 SDK 路径

## 步骤 6: 配置 local.properties

```bash
# 复制示例文件
cp local.properties.example local.properties

# 编辑文件
nano local.properties

# 设置正确的 SDK 路径，例如：
# sdk.dir=/Users/YourUsername/Library/Huawei/sdk
```

## 步骤 7: 安装依赖

在 DevEco Studio 终端中：
```bash
ohpm install
```

## 步骤 8: 同步项目

点击 **Sync Now** 或：
File → Sync Project with Gradle Files

---

## 当前配置文件摘要

### build-profile.json5 (根目录)
- ✅ 无 SDK 版本设置（避免冲突）

### AppScope/app.json5  
- ✅ targetAPIVersion: 11

### entry/build-profile.json5
- ✅ 无 SDK 版本设置

这样可以避免 "SDK versions under both app and product" 的冲突。
