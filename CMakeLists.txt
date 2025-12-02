cmake_minimum_required(VERSION 3.20)
project(EasyWorkBench)
add_definitions(-D_WIN32_WINNT=0x0601)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 指定第三方头文件路径
include_directories(${CMAKE_SOURCE_DIR}/third-party)
include_directories(${CMAKE_SOURCE_DIR}/third-party/asio)
include_directories(${CMAKE_SOURCE_DIR}/third-party/Crow/include)

# 添加微服务子目录
add_subdirectory(backend/user-service)
add_subdirectory(backend/message-service)
add_subdirectory(backend/file-service)
add_subdirectory(backend/gateway)
