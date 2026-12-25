# Display version, ESP8684H4X. Build with ESP-IDF 6.1.1: idf.py build
cmake_minimum_required(VERSION 3.22)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
set(COMPONENTS main)
project(opentoothbrush_plus C ASM)
