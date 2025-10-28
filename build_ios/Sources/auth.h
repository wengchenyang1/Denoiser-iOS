#pragma once

#include <stdint.h>
#include <stdbool.h>

int verify_signature(const char* device_id, const char* license_base64);
char* get_auth_error_message(int code);
time_t get_auth_expired_at();