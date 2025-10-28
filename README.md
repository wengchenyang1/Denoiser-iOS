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

## Framework API

### Objective-C

```objc
#import <DenoiserFramework/Denoiser.h>

// Get shared instance
Denoiser *denoiser = [Denoiser sharedInstance];

// Verify license (optional, disabled by default)
BOOL verified = [denoiser verifyLicense:@"device-id" license:@"license-string"];

// Denoise audio samples
NSArray<NSNumber *> *samples = @[@0.1, @0.2, @-0.3, ...];
NSArray<NSNumber *> *denoised = [denoiser enhance:samples sampleRate:48000];

// Get error message if any
NSString *error = [denoiser getErrorMsg];
```

### Swift

```swift
import DenoiserFramework

let denoiser = Denoiser.shared()

// Verify license (optional)
let verified = denoiser.verifyLicense("device-id", license: "license-string")

// Denoise audio
let samples: [NSNumber] = [0.1, 0.2, -0.3, ...]
let denoised = denoiser.enhance(samples, sampleRate: 48000)

// Get error
let error = denoiser.getErrorMsg()
```

## What to Ship to Clients

To distribute this framework to your clients, package and deliver the following:

### Required Files

1. **DenoiserFramework.xcframework**
   - Location: `build_ios/Frameworks/DenoiserFramework.xcframework/`
   - This is the complete framework bundle containing binaries for both iOS device and simulator

### Integration Instructions for Clients

Create a document (e.g., `INTEGRATION_GUIDE.md`) with these instructions:

#### For Xcode Projects

1. Drag `DenoiserFramework.xcframework` into your Xcode project
2. In your target's "Frameworks, Libraries, and Embedded Content":
   - Ensure DenoiserFramework is set to "Embed & Sign"
3. Import the framework:
   - **Objective-C**: `#import <DenoiserFramework/Denoiser.h>`
   - **Swift**: `import DenoiserFramework`

#### For Swift Package Manager

Add the XCFramework as a binary target in your Package.swift or reference it locally.

#### For CocoaPods

Create a podspec pointing to the XCFramework.

### Optional Documentation

- API reference (methods, parameters, return values)
- Usage examples for common scenarios
- Performance guidelines (recommended sample rates, buffer sizes)
- Troubleshooting guide

### Distribution Package Structure

```text
DenoiserFramework-v1.0/
├── DenoiserFramework.xcframework/
├── INTEGRATION_GUIDE.md
├── API_REFERENCE.md
├── CHANGELOG.md
└── LICENSE.txt
```

### Delivery Methods

1. **Direct download**: Zip the package and host on a secure server
2. **Email**: Send the zip file directly to clients
3. **Private repository**: Host on GitHub/GitLab as a private repo
4. **CDN/Cloud storage**: Upload to S3, Google Drive, Dropbox, etc.

### Security Notes

- The framework contains only compiled binaries - no source code is exposed
- Internal implementation details (rnnoise, algorithms) are hidden
- License verification is included but disabled by default (`ENABLE_LICENSE_CHECK = false`)
- To enable licensing, clients need valid device IDs and license strings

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
