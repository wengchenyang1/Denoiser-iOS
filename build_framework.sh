#!/bin/bash

set -e

PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_IOS_DIR="$PROJECT_DIR/DenoiserFramework"
SOURCES_DIR="$PROJECT_DIR/build_ios/Sources"
BUILD_LIBS_DIR="$PROJECT_DIR/build_ios/Build"
FRAMEWORKS_DIR="$PROJECT_DIR/build_ios/Frameworks"

mkdir -p "$FRAMEWORKS_DIR"
mkdir -p "$BUILD_IOS_DIR"

echo "Creating DenoiserFramework Xcode project..."

# Create framework project structure
cat > "$BUILD_IOS_DIR/DenoiserFramework.h" <<EOF
#import <Foundation/Foundation.h>

FOUNDATION_EXPORT double DenoiserFrameworkVersionNumber;
FOUNDATION_EXPORT const unsigned char DenoiserFrameworkVersionString[];

#import <DenoiserFramework/Denoiser.h>
EOF

# Copy public header
cp "$SOURCES_DIR/Denoiser.h" "$BUILD_IOS_DIR/"
cp "$SOURCES_DIR/Denoiser.m" "$BUILD_IOS_DIR/"
cp "$SOURCES_DIR/denoiser_ios.h" "$BUILD_IOS_DIR/"

# Create Info.plist
cat > "$BUILD_IOS_DIR/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleDevelopmentRegion</key>
    <string>en</string>
    <key>CFBundleExecutable</key>
    <string>DenoiserFramework</string>
    <key>CFBundleIdentifier</key>
    <string>io.sount.DenoiserFramework</string>
    <key>CFBundleInfoDictionaryVersion</key>
    <string>6.0</string>
    <key>CFBundleName</key>
    <string>DenoiserFramework</string>
    <key>CFBundlePackageType</key>
    <string>FMWK</string>
    <key>CFBundleShortVersionString</key>
    <string>1.0</string>
    <key>CFBundleVersion</key>
    <string>1</string>
    <key>NSPrincipalClass</key>
    <string></string>
</dict>
</plist>
EOF

echo "Building framework for iOS device (arm64)..."
xcodebuild -create-xcframework \
    -library "$BUILD_LIBS_DIR/ios-arm64/libdenoiser_core.a" \
    -headers "$BUILD_IOS_DIR" \
    -library "$BUILD_LIBS_DIR/ios-simulator/libdenoiser_core.a" \
    -headers "$BUILD_IOS_DIR" \
    -output "$FRAMEWORKS_DIR/DenoiserFramework.xcframework"

echo "Framework created successfully at $FRAMEWORKS_DIR/DenoiserFramework.xcframework"
