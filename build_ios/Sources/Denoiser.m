#import "Denoiser.h"
#import "denoiser_ios.h"

@implementation Denoiser

+ (instancetype)sharedInstance {
    static Denoiser *sharedInstance = nil;
    static dispatch_once_t onceToken;
    dispatch_once(&onceToken, ^{
        sharedInstance = [[self alloc] init];
    });
    return sharedInstance;
}

- (BOOL)verifyLicense:(NSString *)deviceId license:(NSString *)license {
    const char *device_id_cstr = [deviceId UTF8String];
    const char *license_cstr = [license UTF8String];
    
    bool result = denoiser_verify_license(device_id_cstr, license_cstr);
    return result ? YES : NO;
}

- (NSTimeInterval)getLicenseExpiredAt {
    long timestamp = denoiser_get_license_expired_at();
    return (NSTimeInterval)timestamp;
}

- (NSArray<NSNumber *> *)enhance:(NSArray<NSNumber *> *)samples sampleRate:(int)sampleRate {
    NSUInteger count = [samples count];
    
    float *input = (float *)malloc(sizeof(float) * count);
    for (NSUInteger i = 0; i < count; i++) {
        input[i] = [[samples objectAtIndex:i] floatValue];
    }
    
    float *output = NULL;
    int output_len = denoiser_enhance(input, (int)count, sampleRate, &output);
    
    free(input);
    
    if (output == NULL || output_len == 0) {
        return @[];
    }
    
    NSMutableArray<NSNumber *> *result = [NSMutableArray arrayWithCapacity:output_len];
    for (int i = 0; i < output_len; i++) {
        [result addObject:@(output[i])];
    }
    
    free(output);
    
    return [result copy];
}

- (NSString *)getErrorMsg {
    const char *msg = denoiser_get_error_msg();
    return [NSString stringWithUTF8String:msg];
}

@end
