cmake_minimum_required(VERSION 3.22.1)
project("native-compressor" CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Configure libwebp build options to build only the core library
set(WEBP_BUILD_ANIM_UTILS OFF CACHE INTERNAL "")
set(WEBP_BUILD_CWEBP OFF CACHE INTERNAL "")
set(WEBP_BUILD_DWEBP OFF CACHE INTERNAL "")
set(WEBP_BUILD_GIF2WEBP OFF CACHE INTERNAL "")
set(WEBP_BUILD_IMG2WEBP OFF CACHE INTERNAL "")
set(WEBP_BUILD_VWEBP OFF CACHE INTERNAL "")
set(WEBP_BUILD_WEBPINFO OFF CACHE INTERNAL "")
set(WEBP_BUILD_WEBPMUX OFF CACHE INTERNAL "")
set(WEBP_BUILD_EXTRAS OFF CACHE INTERNAL "")

# Include libwebp subdirectory (which contains its own CMakeLists.txt)
add_subdirectory(libwebp)

# Define our native compressor shared library
add_library(native-compressor SHARED
    native-lib.cpp
    webp_compressor.cpp
)

# Include directories: our own source files and libwebp's public headers
target_include_directories(native-compressor PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/libwebp/src
)

# Link required libraries:
# - webp: Static library compiled from the libwebp subdirectory
# - log: Android NDK logging library (for standard __android_log_print)
# - jnigraphics: Android NDK Bitmap library (allows locking and accessing raw pixels in Bitmap objects)
target_link_libraries(native-compressor
    webp
    log
    jnigraphics
)
