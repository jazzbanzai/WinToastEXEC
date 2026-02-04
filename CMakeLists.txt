cmake_minimum_required(VERSION 3.15)
project(WinToastEXEC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(WinToastEXEC src/main.cpp)

# Link against the WindowsApp library for WinRT/UWP APIs
target_link_libraries(WinToastEXEC PRIVATE windowsapp)
