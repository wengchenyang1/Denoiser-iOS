#!/bin/bash

set -e

PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_IOS_DIR="$PROJECT_DIR/build_ios"
BUILD_DIR="$BUILD_IOS_DIR/Build"
FRAMEWORKS_DIR="$BUILD_IOS_DIR/Frameworks"

mkdir -p "$BUILD_DIR"
mkdir -p "$FRAMEWORKS_DIR"

echo "Building for iOS device (arm64)..."
cmake -S "$BUILD_IOS_DIR" -B "$BUILD_DIR/ios-arm64" \
    -DCMAKE_SYSTEM_NAME=iOS \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$BUILD_DIR/ios-arm64/install"

cmake --build "$BUILD_DIR/ios-arm64" --config Release
cmake --install "$BUILD_DIR/ios-arm64" --config Release

echo "Building for iOS Simulator (x86_64, arm64)..."
cmake -S "$BUILD_IOS_DIR" -B "$BUILD_DIR/ios-simulator" \
    -DCMAKE_SYSTEM_NAME=iOS \
    -DCMAKE_OSX_ARCHITECTURES="x86_64;arm64" \
    -DCMAKE_OSX_SYSROOT=iphonesimulator \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$BUILD_DIR/ios-simulator/install"

cmake --build "$BUILD_DIR/ios-simulator" --config Release
cmake --install "$BUILD_DIR/ios-simulator" --config Release

echo "Build completed successfully!"
echo "Static libraries created in $BUILD_DIR"
