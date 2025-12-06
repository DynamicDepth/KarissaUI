# Karissa UI - ESP32-S3 7" Touchscreen Project
# For Waveshare ESP32-S3-7.0-inch development kit
cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS
    $ENV{IDF_PATH}/components
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(karissa_ui)
