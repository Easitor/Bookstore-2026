cmake_minimum_required(VERSION 3.16)

project(Bookstore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 前置题可单独构建。
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/2967.cpp")
    add_executable(prework_2967 EXCLUDE_FROM_ALL 2967.cpp)
endif()

# 主程序的模块随开发进度逐个加入。
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
    add_executable(code src/main.cpp)
    target_include_directories(code PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

    foreach(module IN ITEMS command account book log disk_index)
        set(module_source "src/${module}.cpp")
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${module_source}")
            target_sources(code PRIVATE "${module_source}")
        endif()
    endforeach()
endif()
