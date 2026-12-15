cmake_minimum_required(VERSION 3.25)
project(webdashers360_probe C)

add_executable(webdashers360_probe main.c)
set_target_properties(webdashers360_probe PROPERTIES C_STANDARD 17 C_EXTENSIONS ON)
target_compile_options(webdashers360_probe PRIVATE -Wall -Wextra -Werror)
xsdk_add_xex(webdashers360_probe)
