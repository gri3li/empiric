cmake_minimum_required(VERSION 3.20)
project(tfvfs C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(FUSE3 REQUIRED IMPORTED_TARGET fuse3)

add_executable(tfvfs tfvfs.c)
target_compile_options(tfvfs PRIVATE -Wall -Wextra)
target_link_libraries(tfvfs PRIVATE PkgConfig::FUSE3)

install(TARGETS tfvfs RUNTIME DESTINATION bin)
