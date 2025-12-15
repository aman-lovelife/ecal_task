#!/bin/bash

echo "=== 构建 eCAL Task Mini ==="

# 创建构建目录
mkdir -p build
cd build

# 配置
echo "配置项目..."
cmake .. || { echo "CMake 配置失败"; exit 1; }

# 编译
echo "编译项目..."
make -j$(nproc) || { echo "编译失败"; exit 1; }

echo ""
echo "✓ 构建成功！"
echo ""
echo "运行示例:"
echo "  终端1: ./server_demo"
echo "  终端2: ./client_demo"
