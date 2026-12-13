cmake_minimum_required(VERSION 3.16)
project(camera_capture LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 大恒 GalaxySDK 根目录（Linux 版目录结构：inc/ 头文件，lib/x86_64/ 动态库）
set(GALAXY_SDK_ROOT "/home/suixi/work/Galaxy_Linux-x86_Gige-U3_32bits-64bits_2.6.2611.9241/Galaxy_Linux-x86/Galaxy_camera"
    CACHE PATH "GalaxySDK root")
set(GALAXY_SDK_INCLUDE_DIR "${GALAXY_SDK_ROOT}/inc")
set(GALAXY_SDK_LIB_DIR "${GALAXY_SDK_ROOT}/lib/x86_64")

if(NOT EXISTS "${GALAXY_SDK_INCLUDE_DIR}/GxIAPI.h")
    message(FATAL_ERROR "未找到 GxIAPI.h，请检查 GALAXY_SDK_ROOT: ${GALAXY_SDK_ROOT}")
endif()

# OpenCV（用于显示，可按需移除）
find_package(OpenCV REQUIRED)

# yaml-cpp
find_package(yaml-cpp REQUIRED)

add_executable(camera_capture
    src/main.cpp
    src/camera_capture.cpp
)

target_include_directories(camera_capture PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${GALAXY_SDK_INCLUDE_DIR}           # GxIAPI.h / DxImageProc.h 所在目录
)

target_link_directories(camera_capture PRIVATE
    ${GALAXY_SDK_LIB_DIR}               # libgxiapi.so 所在目录
)

target_link_libraries(camera_capture PRIVATE
    gxiapi                               # 大恒核心库
    ${OpenCV_LIBS}
    yaml-cpp                             # Ubuntu 22.04 旧版 target 名为 yaml-cpp
)

# Ubuntu 22.04 的 libyaml-cpp-dev 可能仍用旧 target 名；
# 如果 find_package 报 “yaml-cpp::yaml-cpp” 找不到，改成上面的 yaml-cpp 即可。
# 运行时无需手动设置 LD_LIBRARY_PATH
set_target_properties(camera_capture PROPERTIES
    BUILD_RPATH "${GALAXY_SDK_LIB_DIR}"
)
