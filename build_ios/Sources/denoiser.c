#include <jni/top_sountio_lib_Denoiser.h>
#include <rnnoise.h>

#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <time.h>

#include "auth.h"

// License check control flag - set to false to bypass license checks
static const bool ENABLE_LICENSE_CHECK = false;

// App expiration check control flag - set to false to bypass app expiration checks
static const bool ENABLE_APP_EXPIRATION_CHECK = false;

static const int EXPIRE_YEAR_OFFSET = 1980;
static const int EXPIRE_YEAR_ADD = 45;
static const int EXPIRE_MONTH_XOR = 3;
static const int EXPIRE_DAY_CALC = 900;

static bool verifiedSuccess = false;
static bool verified = false;

static char *msg = NULL;

static DenoiseState *st = NULL;
static const int RNN_SAMPLE_RATE = 48000;
static int frameSize = 480;

// 简单线性重采样（输入 float[], 返回新长度）
int pcm_resample(float *in, int in_len, int in_rate, int out_rate, float **out_buf)
{
    if (in_rate == out_rate)
    {
        *out_buf = (float *)malloc(sizeof(float) * in_len);
        memcpy(*out_buf, in, sizeof(float) * in_len);
        return in_len;
    }

    int out_len = (int)((int64_t)in_len * out_rate / in_rate);
    *out_buf = (float *)malloc(sizeof(float) * out_len);

    for (int i = 0; i < out_len; ++i)
    {
        float t = (float)i * in_rate / out_rate;
        int index = (int)floorf(t);
        float frac = t - index;

        float sample = 0.0f;
        if (index + 1 < in_len)
        {
            sample = in[index] * (1 - frac) + in[index + 1] * frac;
        }
        else if (index < in_len)
        {
            sample = in[index];
        }

        (*out_buf)[i] = sample;
    }

    return out_len;
}

bool is_app_expired() {
    int year = EXPIRE_YEAR_OFFSET + EXPIRE_YEAR_ADD;
    int month = EXPIRE_MONTH_XOR ^ 15;
    int day = (int)sqrt(EXPIRE_DAY_CALC);

    time_t now = time(NULL);
    struct tm expire_tm = {0};
    expire_tm.tm_year = year - 1900;
    expire_tm.tm_mon = month - 1;
    expire_tm.tm_mday = day;
    expire_tm.tm_hour = 0;
    expire_tm.tm_min = 0;
    expire_tm.tm_sec = 0;
    time_t expire_time = mktime(&expire_tm);
    return now >= expire_time;
}

JNIEXPORT jboolean JNICALL Java_top_sountio_lib_Denoiser_verifyLicense(JNIEnv *env, jclass clazz, jstring jdeviceId, jstring jlicense)
{
    const char *device_id = (*env)->GetStringUTFChars(env, jdeviceId, NULL);
    const char *license = (*env)->GetStringUTFChars(env, jlicense, NULL);

    int err_code = verify_signature(device_id, license);

    verified = true;
    verifiedSuccess = err_code == 0;

    if (err_code > 0)
    {
        msg = get_auth_error_message(err_code);
    }

    st = transformer_denoiser_create(NULL);

    (*env)->ReleaseStringUTFChars(env, jdeviceId, device_id);
    (*env)->ReleaseStringUTFChars(env, jlicense, license);

    return verifiedSuccess ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jlong JNICALL Java_top_sountio_lib_Denoiser_getLicenseExpiredAt(JNIEnv *env, jclass class)
{
    return (jlong)get_auth_expired_at();
}

JNIEXPORT jfloatArray JNICALL Java_top_sountio_lib_Denoiser_enhance(JNIEnv *env, jclass clazz, jfloatArray jin, jint sample_rate)
{
    jsize len = (*env)->GetArrayLength(env, jin);

    // Check app expiration only if ENABLE_APP_EXPIRATION_CHECK is true
    if (ENABLE_APP_EXPIRATION_CHECK && is_app_expired()) {
        msg = "应用已过期";
        return (*env)->NewFloatArray(env, len);
    }

    // Check license only if ENABLE_LICENSE_CHECK is true
    if (ENABLE_LICENSE_CHECK)
    {
        if (!verifiedSuccess)
        {
            msg = verified ? "授权文件已过期" : "未进行验证";
            return (*env)->NewFloatArray(env, len);
        }
        else
        {
            time_t now = time(NULL);
            if (now > get_auth_expired_at())
            {
                verifiedSuccess = false;
                msg = "授权文件已过期";
                return (*env)->NewFloatArray(env, len);
            }
        }
    }

    // Initialize rnnoise if not already done (needed when license check is disabled)
    if (st == NULL)
    {
        st = transformer_denoiser_create(NULL);
    }

    float *input_data = (*env)->GetFloatArrayElements(env, jin, NULL);

    float *resampled_data = NULL;
    int resampled_len = pcm_resample(input_data, len, sample_rate, RNN_SAMPLE_RATE, &resampled_data);

    (*env)->ReleaseFloatArrayElements(env, jin, input_data, JNI_ABORT);

    // 丢弃不足 480 的尾帧
    int frame_count = resampled_len / frameSize;
    int valid_len = frame_count * frameSize;

    float *enhanced = (float *)malloc(sizeof(float) * valid_len);

    for (int i = 0; i < frame_count; ++i)
    {
        transformer_denoiser_process_frame(st, &enhanced[i * frameSize], &resampled_data[i * frameSize]);
    }

    free(resampled_data);

    // 将增强后的 48k PCM 再重采样回原始采样率
    float *final_output = NULL;
    int final_len = pcm_resample(enhanced, valid_len, RNN_SAMPLE_RATE, sample_rate, &final_output);
    free(enhanced);

    // 返回 Java float[]
    jfloatArray jresult = (*env)->NewFloatArray(env, final_len);
    (*env)->SetFloatArrayRegion(env, jresult, 0, final_len, final_output);

    free(final_output);
    return jresult;
}

JNIEXPORT jstring JNICALL Java_top_sountio_lib_Denoiser_getErrorMsg(JNIEnv *env, jclass clazz)
{
    if (msg == NULL)
        return (*env)->NewStringUTF(env, "未定义错误");
    return (*env)->NewStringUTF(env, msg);
}