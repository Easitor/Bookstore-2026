cmake_minimum_required(VERSION 3.16)

project(Bookstore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 书店管理系统，评测要求可执行文件名为 code。
add_executable(code
    src/main.cpp
    src/command.cpp
    src/account.cpp
    src/book.cpp
    src/log.cpp
    src/disk_index.cpp
    include/command.hpp
    include/account.hpp
    include/book.hpp
    include/log.hpp
    include/disk_index.hpp
    include/record_file.hpp
)

target_include_directories(code PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

# 前置题仅在本地存在时可单独构建。
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/2967.cpp")
    add_executable(prework_2967 EXCLUDE_FROM_ALL 2967.cpp)
endif()
