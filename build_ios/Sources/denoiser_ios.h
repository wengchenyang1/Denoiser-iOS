#ifndef DENOISER_IOS_H
#define DENOISER_IOS_H

#include <stdbool.h>

bool denoiser_verify_license(const char *device_id, const char *license);
long denoiser_get_license_expired_at(void);
int denoiser_enhance(const float *input, int input_len, int sample_rate, float **output);
const char* denoiser_get_error_msg(void);

#endif
