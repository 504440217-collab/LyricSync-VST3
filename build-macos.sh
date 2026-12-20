#!/bin/bash
# LyricSync macOS 一键构建（VST3 + AU + Standalone 通用二进制）
# 需要：Xcode Command Line Tools（xcode-select --install）和 CMake（brew install cmake）
set -e
cd "$(dirname "$0")"

echo "[1/4] 准备 JUCE 7.0.12 ..."
if [ ! -f third_party/JUCE/CMakeLists.txt ]; then
  git clone --depth 1 --branch 7.0.12 https://github.com/juce-framework/JUCE.git third_party/JUCE
fi

echo "[2/4] 修补 JUCE（适配 macOS 15 SDK）..."
python3 tools/patch_juce_macos15.py third_party/JUCE

echo "[3/4] Configure + Build (VST3 + AU + Standalone)..."
cmake -S . -B build-macos -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR="$PWD/third_party/JUCE"
cmake --build build-macos --config Release --parallel 4 --target LyricSync_All

echo "[4/4] 产物："
ls -d build-macos/LyricSync_artefacts/Release/VST3/LyricSync.vst3 \
      build-macos/LyricSync_artefacts/Release/AU/LyricSync.component \
      build-macos/LyricSync_artefacts/Release/Standalone/LyricSync.app

cat << 'EOF'

装到系统里（可选）：
  VST3 → ~/Library/Audio/Plug-Ins/VST3/
  AU   → ~/Library/Audio/Plug-Ins/Components/   （Logic Pro / GarageBand 用这个）
  Standalone → 直接双击 .app

首次打开如果被 Gatekeeper 拦（未签名/未公证），右键 → 打开，或执行：
  xattr -dr com.apple.quarantine LyricSync.app LyricSync.vst3 LyricSync.component
EOF
