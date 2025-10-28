#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

@interface Denoiser : NSObject

+ (instancetype)sharedInstance;

- (BOOL)verifyLicense:(NSString *)deviceId license:(NSString *)license;

- (NSTimeInterval)getLicenseExpiredAt;

- (NSArray<NSNumber *> *)enhance:(NSArray<NSNumber *> *)samples sampleRate:(int)sampleRate;

- (NSString *)getErrorMsg;

@end

NS_ASSUME_NONNULL_END
