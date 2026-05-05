#!/bin/bash
# 鸿蒙项目配置检查脚本

echo "========================================"
echo "鸿蒙项目配置检查"
echo "========================================"
echo ""

# 检查必需的配置文件
echo "检查根目录配置文件..."
files=(
    "build-profile.json5"
    "oh-package.json5"
    "hvigorfile.ts"
    "hvigor/hvigor-config.json5"
    "AppScope/app.json5"
)

for file in "${files[@]}"; do
    if [ -f "$file" ]; then
        echo "✓ $file"
    else
        echo "✗ $file (缺失)"
    fi
done

echo ""
echo "检查 entry 模块配置文件..."
entry_files=(
    "entry/build-profile.json5"
    "entry/oh-package.json5"
    "entry/hvigorfile.ts"
    "entry/src/main/module.json5"
    "entry/src/main/ets/entryability/EntryAbility.ets"
    "entry/src/main/ets/pages/Index.ets"
    "entry/src/main/cpp/CMakeLists.txt"
    "entry/src/main/cpp/napi_init.cpp"
    "entry/src/main/cpp/types/libentry/index.d.ts"
)

for file in "${entry_files[@]}"; do
    if [ -f "$file" ]; then
        echo "✓ $file"
    else
        echo "✗ $file (缺失)"
    fi
done

echo ""
echo "检查资源文件..."
resource_files=(
    "entry/src/main/resources/base/element/string.json"
    "entry/src/main/resources/base/profile/main_pages"
    "AppScope/resources/base/element/string.json"
)

for file in "${resource_files[@]}"; do
    if [ -f "$file" ]; then
        echo "✓ $file"
    else
        echo "✗ $file (缺失)"
    fi
done

echo ""
echo "检查本地配置..."
if [ -f "local.properties" ]; then
    echo "✓ local.properties (存在)"
    echo "  SDK 路径: $(grep sdk.dir local.properties 2>/dev/null || echo '未配置')"
else
    echo "✗ local.properties (缺失)"
    echo "  提示: 复制 local.properties.example 为 local.properties 并配置 SDK 路径"
fi

echo ""
echo "========================================"
echo "检查完成"
echo "========================================"
