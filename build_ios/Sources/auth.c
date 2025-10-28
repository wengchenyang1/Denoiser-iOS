#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

#include <cJSON.h>

#include "aes.h"
#include "base64.h"
#include "sha256.h"

#ifdef __ANDROID__
#include <android/log.h>
#define LOG_DEBUG(tag, ...) __android_log_print(ANDROID_LOG_DEBUG, tag, __VA_ARGS__)
#else
#include <stdio.h>
#define LOG_DEBUG(tag, ...) printf(__VA_ARGS__); printf("\n")
#endif

#define TAG "DenoiserLicense"

static const char* AUTH_KEY = "io.sount.lib.denoiser";

static time_t expired_at;

char* get_auth_error_message(int code) {
    switch (code) {
        case 0:
            return "验证成功：设备已授权";
        case 1:
            return "错误：设备ID或授权字符串为空";
//        case 2:
//            return "错误：授权文件Base64解码失败（外层）";
//        case 3:
//            return "错误：外层JSON解析失败";
//        case 4:
//            return "错误：外层JSON缺少salt或license字段";
//        case 5:
//            return "错误：内层Base64解码失败，或数据长度非法（非16字节对齐）";
//        case 6:
//            return "错误：解密后的JSON解析失败";
//        case 7:
//            return "错误：内层JSON字段缺失或格式错误（created_at, expired_at, device_ids）";
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            return "错误：授权文件无效";
        case 8:
            return "错误：授权未生效或已过期";
        case 9:
            return "错误：设备未在授权列表中";
        default:
            return "未知错误";
    }
}

time_t get_auth_expired_at() {
    return expired_at;
}

// 拼接 key + salt 并生成 SHA256 作为 AES-256 密钥
void derive_key_from_salt(const char* salt, uint8_t* out_key /*32 bytes*/) {
    char combined[512] = {0};
    snprintf(combined, sizeof(combined), "%s%s", AUTH_KEY, salt);
    sha256((const uint8_t*)combined, strlen(combined), out_key);
}

int verify_signature(const char* device_id, const char* license_base64_text) {
    if (!device_id || !license_base64_text) {
        // __android_log_print(ANDROID_LOG_ERROR, TAG, "device_id or license is NULL");
        return 1;
    }

    //  __android_log_print(ANDROID_LOG_INFO, TAG, "Starting license verification...");

    // Step 1: 最外层 Base64 解码
    unsigned char outer_json_buf[4096];
    unsigned int outer_len = base64_decode(license_base64_text, strlen(license_base64_text), outer_json_buf);
    if (outer_len == 0) {
        //  __android_log_print(ANDROID_LOG_ERROR, TAG, "Failed to base64 decode outer license");
        return 2;
    }
    outer_json_buf[outer_len] = '\0'; // Null terminate for cJSON_Parse
    // __android_log_print(ANDROID_LOG_INFO, TAG, "Outer JSON decoded: %s", outer_json_buf);

    // Step 2: 解析外层 JSON
    cJSON* outer = cJSON_Parse((const char*)outer_json_buf);
    if (!outer) {
        //  __android_log_print(ANDROID_LOG_ERROR, TAG, "Failed to parse outer JSON");
        return 3;
    }

    const cJSON* salt_json = cJSON_GetObjectItem(outer, "salt");
    const cJSON* license_b64_json = cJSON_GetObjectItem(outer, "license");

    if (!cJSON_IsString(salt_json) || !cJSON_IsString(license_b64_json)) {
        //  __android_log_print(ANDROID_LOG_ERROR, TAG, "Missing 'salt' or 'license' in outer JSON");
        cJSON_Delete(outer);
        return 4;
    }

    const char* salt = salt_json->valuestring;
    const char* license_b64 = license_b64_json->valuestring;
    // __android_log_print(ANDROID_LOG_INFO, TAG, "Salt: %s", salt);

    // Step 3: derive AES-256 key from salt + secret
    uint8_t key[32];
    derive_key_from_salt(salt, key);
    //  __android_log_print(ANDROID_LOG_INFO, TAG, "Derived AES key: %s", key);

    // Step 4: decode inner base64 license
    unsigned char encrypted[4096];
    unsigned int encrypted_len = base64_decode(license_b64, strlen(license_b64), encrypted);
    if (encrypted_len == 0 || encrypted_len % 16 != 0) {
        //   __android_log_print(ANDROID_LOG_ERROR, TAG, "Invalid base64 license or length not multiple of 16");
        cJSON_Delete(outer);
        return 5;
    }

    // Step 5: AES decrypt (ECB, block by block)
    uint8_t* w = aes_init(32); // 256-bit
    aes_key_expansion(key, w);

    unsigned char decrypted[4096];
    for (unsigned int i = 0; i < encrypted_len; i += 16) {
        aes_inv_cipher(encrypted + i, decrypted + i, w);
    }
    free(w);
    decrypted[encrypted_len] = '\0';

    // __android_log_print(ANDROID_LOG_INFO, TAG, "Decrypted license JSON: %s", decrypted);

    // Step 6: 解析内层 JSON
    cJSON* inner = cJSON_Parse((const char*)decrypted);
    if (!inner) {
        //  __android_log_print(ANDROID_LOG_ERROR, TAG, "Failed to parse inner JSON");
        cJSON_Delete(outer);
        return 6;
    }

    const cJSON* created = cJSON_GetObjectItem(inner, "created_at");
    const cJSON* expired = cJSON_GetObjectItem(inner, "expired_at");
    const cJSON* device_ids = cJSON_GetObjectItem(inner, "device_ids");

    if (!cJSON_IsNumber(created) || !cJSON_IsNumber(expired) || !cJSON_IsArray(device_ids)) {
        //    __android_log_print(ANDROID_LOG_ERROR, TAG, "Invalid fields in inner JSON");
        cJSON_Delete(outer);
        cJSON_Delete(inner);
        return 7;
    }

    // Step 7: 检查时间有效性
    time_t now = time(NULL);
    if (now < (time_t)created->valuedouble || now > (time_t)expired->valuedouble) {
//        __android_log_print(ANDROID_LOG_WARN, TAG, "License expired or not yet valid. now=%ld, created=%ld, expired=%ld",
//                            now, (long)created->valuedouble, (long)expired->valuedouble);
        cJSON_Delete(outer);
        cJSON_Delete(inner);
        return 8;
    }

    expired_at = (time_t)expired->valuedouble;

    // Step 8: 检查 device_id 是否在授权列表中
    bool found = false;
    cJSON* item = NULL;
    cJSON_ArrayForEach(item, device_ids) {
        if (cJSON_IsString(item) && strcmp(item->valuestring, device_id) == 0) {
            found = true;
            break;
        }
    }

    if (!found) {
        LOG_DEBUG(TAG, "Device ID %s not found in license", device_id);
    } else {
        LOG_DEBUG(TAG, "Device ID verified successfully");
    }

    cJSON_Delete(outer);
    cJSON_Delete(inner);
    return found ? 0 : 9;
}


