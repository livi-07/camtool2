cmake_minimum_required(VERSION 3.21)
project(P1Empty LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

set(OpenCV_DIR "D:/work/opencv/build/x64/vc16/lib")


find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(OpenCV REQUIRED)

add_executable(CamTool2 src/main.cpp
    src/CameraWorker.h
    src/CameraWorker.cpp)
target_include_directories(CamTool2 PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(CamTool2 PRIVATE Qt6::Widgets ${OpenCV_LIBS})



