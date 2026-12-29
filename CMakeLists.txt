cmake_minimum_required(VERSION 3.16)
project(MinimalQt6App LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(aes-app src/main.cpp src/input_section_widget.cpp src/text_formats.cpp src/crypto.cpp)
target_link_libraries(aes-app PRIVATE Qt6::Widgets)
