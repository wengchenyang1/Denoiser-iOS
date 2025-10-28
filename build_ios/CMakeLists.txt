cmake_minimum_required(VERSION 3.10)

project(DenoiserFramework LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_C_FLAGS_RELEASE "-O2 -fvisibility=hidden -Wall -Wno-null-dereference -Wno-deprecated-declarations -Wno-#warnings")

# Add cJSON as static library
add_library(cjson STATIC
    ${CMAKE_SOURCE_DIR}/Sources/cJSON/cJSON.c
)

target_include_directories(cjson PUBLIC
    ${CMAKE_SOURCE_DIR}/Sources/cJSON
)

# Include directories (rnnoise headers remain private)
include_directories(
    ${CMAKE_SOURCE_DIR}/Sources
    ${CMAKE_SOURCE_DIR}/Sources/rnnoise/include
    ${CMAKE_SOURCE_DIR}/Sources/rnnoise/src
    ${CMAKE_SOURCE_DIR}/Sources/cJSON
)

# Source files
add_library(denoiser_core STATIC
    ${CMAKE_SOURCE_DIR}/Sources/denoiser_ios.c
    ${CMAKE_SOURCE_DIR}/Sources/auth.c
    ${CMAKE_SOURCE_DIR}/Sources/aes.c
    ${CMAKE_SOURCE_DIR}/Sources/base64.c
    ${CMAKE_SOURCE_DIR}/Sources/sha256.c
    ${CMAKE_SOURCE_DIR}/Sources/gmult.c
    ${CMAKE_SOURCE_DIR}/Sources/rnnoise/src/denoise.c
    ${CMAKE_SOURCE_DIR}/Sources/rnnoise/src/rnn.c
    ${CMAKE_SOURCE_DIR}/Sources/rnnoise/src/pitch.c
    ${CMAKE_SOURCE_DIR}/Sources/rnnoise/src/kiss_fft.c
    ${CMAKE_SOURCE_DIR}/Sources/rnnoise/src/celt_lpc.c
    ${CMAKE_SOURCE_DIR}/Sources/rnnoise/src/nnet.c
    ${CMAKE_SOURCE_DIR}/Sources/rnnoise/src/nnet_default.c
    ${CMAKE_SOURCE_DIR}/Sources/rnnoise/src/parse_lpcnet_weights.c
    ${CMAKE_SOURCE_DIR}/Sources/rnnoise/src/rnnoise_data.c
    ${CMAKE_SOURCE_DIR}/Sources/rnnoise/src/rnnoise_tables.c
)

target_link_libraries(denoiser_core
    cjson
)
