cmake_minimum_required(VERSION 3.20)
project(ask VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_path(HTTPLIB_INCLUDE_DIR httplib.h REQUIRED)
find_package(nlohmann_json REQUIRED)
find_library(READLINE_LIB readline REQUIRED)

add_executable(ask
    src/main.cpp
    src/allam.cpp
    src/chat.cpp
    src/prompt.cpp
    src/render.cpp
    src/term.cpp
)
target_compile_options(ask PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(ask PRIVATE ${HTTPLIB_INCLUDE_DIR})
target_link_libraries(ask PRIVATE nlohmann_json::nlohmann_json ${READLINE_LIB})

install(TARGETS ask)
