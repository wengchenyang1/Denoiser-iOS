# Denoiser iOS Framework

Audio denoising framework for iOS applications. This framework provides a simple API to denoise audio buffers using advanced signal processing techniques.

## Building the Framework

### Prerequisites

- macOS with Xcode 12+ installed
- CMake 3.10 or higher
- iOS SDK 12.0+

### Build Steps

1. **Build static libraries** (for iOS device and simulator):

   ```bash
   ./build.sh
   ```

   This creates optimized static libraries in `build_ios/Build/` for:
   - iOS device (arm64)
   - iOS Simulator (x86_64, arm64)

2. **Build the XCFramework**:

   ```bash
   ./build_framework.sh
   ```

   This generates the final framework at:
   `build_ios/Frameworks/DenoiserFramework.xcframework`

### Complete Build

To build everything from scratch:

```bash
./build.sh && ./build_framework.sh
```

For client integration and distribution instructions, see `doc/CLIENT_GUIDE.md`.

## Project Structure

```text
build_ios/
├── Sources/                    # Source files (not shipped)
│   ├── Denoiser.h             # Public Objective-C API
│   ├── Denoiser.m             # Objective-C implementation
│   ├── denoiser_ios.c/h       # iOS-adapted C implementation
│   ├── auth.c/h               # License verification
│   ├── aes.c/h                # Encryption utilities
│   ├── rnnoise/               # Audio processing (hidden)
│   └── cJSON/                 # JSON parsing
├── Build/                     # Build outputs (generated, not shipped)
└── Frameworks/                # Final framework (ship this)
    └── DenoiserFramework.xcframework/
```

## License Check

License verification is **disabled by default**. To enable:

1. Edit `build_ios/Sources/denoiser_ios.c`
2. Change `ENABLE_LICENSE_CHECK` to `true`
3. Rebuild the framework

## Support

For integration issues or questions, provide:

- Xcode version
- iOS deployment target
- Error messages or logs
- Sample code showing the issue

---

**Version:** 1.0  
**Last Updated:** October 2025
