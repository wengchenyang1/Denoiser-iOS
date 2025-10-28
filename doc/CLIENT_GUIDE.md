# Denoiser iOS Framework - Client Integration Guide

This guide provides instructions for integrating and distributing the Denoiser iOS Framework in your applications.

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

## License Verification

If the framework is configured with license checking enabled, you must verify the license before denoising. Otherwise, the enhance function will return empty data.

### Swift Example

```swift
import DenoiserFramework

class AudioProcessor {
    private let denoiser = Denoiser.shared()
    
    func verifyLicense() -> Bool {
        // Get device ID (use UIDevice identifier or custom method)
        let deviceId = UIDevice.current.identifierForVendor?.uuidString ?? "unknown"
        
        // Load license from bundle or hardcoded
        guard let license = loadLicenseFromBundle() else {
            print("License file not found")
            return false
        }
        
        let result = denoiser.verifyLicense(deviceId, license: license)
        if result {
            print("License verified successfully")
        } else {
            print("License verification failed: \(denoiser.getErrorMsg())")
        }
        return result
    }
    
    private func loadLicenseFromBundle() -> String? {
        guard let url = Bundle.main.url(forResource: "license", withExtension: "key"),
              let data = try? Data(contentsOf: url),
              let license = String(data: data, encoding: .utf8) else {
            return nil
        }
        return license
    }
}
```

## Denoising Usage

### Core Denoising Code

```swift
import DenoiserFramework

class AudioProcessor {
    private let denoiser = Denoiser.shared()
    
    func denoiseAudioBuffer(_ buffer: [Float], sampleRate: Int) -> [Float] {
        // Convert Float array to NSNumber array
        let inputSamples = buffer.map { NSNumber(value: $0) }
        
        // Denoise
        let denoisedSamples = denoiser.enhance(inputSamples, sampleRate: sampleRate)
        
        // Convert back to Float array
        return denoisedSamples.map { $0.floatValue }
    }
}
```

### Example: Record and Denoise Audio

This example records 1 second of audio and plays it back denoised.

```swift
import AVFoundation
import DenoiserFramework

class AudioRecorder {
    private let denoiser = Denoiser.shared()
    private var audioEngine = AVAudioEngine()
    private var audioBuffer: [Float] = []
    private let sampleRate: Double = 16000 // or 48000
    
    func recordAndDenoise() {
        let inputNode = audioEngine.inputNode
        let inputFormat = inputNode.inputFormat(forBus: 0)
        
        // Set up recording format
        let recordingFormat = AVAudioFormat(commonFormat: .pcmFormatFloat32, 
                                          sampleRate: sampleRate, 
                                          channels: 1, 
                                          interleaved: false)!
        
        inputNode.installTap(onBus: 0, bufferSize: 1024, format: recordingFormat) { buffer, time in
            // Collect audio data
            let channelData = buffer.floatChannelData![0]
            let frameLength = Int(buffer.frameLength)
            
            for i in 0..<frameLength {
                self.audioBuffer.append(channelData[i])
            }
            
            // Check if we have enough data (1 second)
            if self.audioBuffer.count >= Int(self.sampleRate) {
                inputNode.removeTap(onBus: 0)
                self.processAndPlay()
            }
        }
        
        do {
            try audioEngine.start()
            print("Recording started")
        } catch {
            print("Failed to start recording: \(error)")
        }
    }
    
    private func processAndPlay() {
        // Convert to NSNumber array
        let inputSamples = audioBuffer.map { NSNumber(value: $0) }
        
        // Denoise
        let denoisedSamples = denoiser.enhance(inputSamples, sampleRate: Int(sampleRate))
        
        // Convert back to Float array
        let outputBuffer = denoisedSamples.map { $0.floatValue }
        
        print("Denoising completed")
        
        // Play the denoised audio
        playAudio(outputBuffer, sampleRate: sampleRate)
    }
    
    private func playAudio(_ buffer: [Float], sampleRate: Double) {
        let audioFormat = AVAudioFormat(commonFormat: .pcmFormatFloat32, 
                                      sampleRate: sampleRate, 
                                      channels: 1, 
                                      interleaved: false)!
        
        do {
            let audioPlayer = try AVAudioPlayer(data: Data(fromAudioBuffer: buffer, format: audioFormat))
            audioPlayer.play()
        } catch {
            print("Failed to play audio: \(error)")
        }
    }
}

// Extension to convert Float array to Data
extension Data {
    init(fromAudioBuffer buffer: [Float], format: AVAudioFormat) {
        let dataSize = buffer.count * MemoryLayout<Float>.size
        self.init(bytes: buffer, count: dataSize)
    }
}
```

### Chunked Denoising Processing Flow

For real-time audio processing, you can process audio in chunks:

```swift
class RealTimeAudioProcessor {
    private let denoiser = Denoiser.shared()
    private let chunkSize = 16000 // 1 second at 16kHz
    private var audioQueue = DispatchQueue(label: "audio.processing")
    
    func processAudioChunk(_ chunk: [Float], sampleRate: Int, completion: @escaping ([Float]) -> Void) {
        audioQueue.async {
            let inputSamples = chunk.map { NSNumber(value: $0) }
            let denoisedSamples = self.denoiser.enhance(inputSamples, sampleRate: sampleRate)
            let outputChunk = denoisedSamples.map { $0.floatValue }
            completion(outputChunk)
        }
    }
}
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

---

**Version:** 1.0  
**Last Updated:** October 2025
