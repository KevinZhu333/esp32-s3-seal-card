# Adapted for the offline seal-card milestone from Waveshare's
# examples/esp-idf/02_lvgl_demo_v9/CMakeLists.txt at
# e86eff98e8b63d84285a5c8a5b39cca1adde7815 (Apache-2.0).
cmake_minimum_required(VERSION 3.16)

# P-001: this standalone firmware supports only the ESP32-S3 board.
set(IDF_TARGET "esp32s3" CACHE STRING "Supported target")
# P-003/P-004: resolve only main and its explicit display/touch dependencies.
set(COMPONENTS main)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(offline_seal_card)
