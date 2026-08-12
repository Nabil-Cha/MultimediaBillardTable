cmake_minimum_required(VERSION 3.16)
project(CameraTracking)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED)

set(ONNXRUNTIME_DIR "" CACHE PATH "Path to ONNX Runtime GPU/CPU package")

add_executable(opencv_app
    src/main.cpp
    src/ball_tracking.cpp
    src/yolo_detector.cpp
    src/yolo_controls.cpp
    src/table_mask.cpp
    src/display.cpp
    src/setup.cpp
    src/input_controls.cpp
    src/color_tracking.cpp
    src/type_tracking.cpp
    src/pocket_detection.cpp
    src/tracking_publisher.cpp
    src/CueDetector.cpp
    src/config_writer.cpp
    src/window_loadout.cpp
)

target_include_directories(opencv_app PRIVATE
    include
    ${OpenCV_INCLUDE_DIRS}
)

if (EXISTS "${ONNXRUNTIME_DIR}/include/onnxruntime_cxx_api.h")
    set(ONNXRUNTIME_INCLUDE_DIR "${ONNXRUNTIME_DIR}/include")
elseif (EXISTS "${ONNXRUNTIME_DIR}/include/onnxruntime/onnxruntime_cxx_api.h")
    # Homebrew installs the public headers in include/onnxruntime.
    set(ONNXRUNTIME_INCLUDE_DIR "${ONNXRUNTIME_DIR}/include/onnxruntime")
endif()

if (ONNXRUNTIME_INCLUDE_DIR)
    target_include_directories(opencv_app PRIVATE "${ONNXRUNTIME_INCLUDE_DIR}")
    target_link_directories(opencv_app PRIVATE "${ONNXRUNTIME_DIR}/lib")
    target_link_libraries(opencv_app PRIVATE onnxruntime)
    target_compile_definitions(opencv_app PRIVATE HAVE_ONNXRUNTIME=1)
else()
    message(STATUS "ONNXRUNTIME_DIR not provided or invalid. YOLO mode will fall back to Hough.")
endif()

target_link_libraries(opencv_app PRIVATE
    ${OpenCV_LIBS}
)

if (WIN32)
    target_compile_definitions(opencv_app PRIVATE PLATFORM_WINDOWS)
    target_link_libraries(opencv_app PRIVATE ws2_32 user32)
elseif (UNIX)
    target_compile_definitions(opencv_app PRIVATE PLATFORM_LINUX)
endif()
