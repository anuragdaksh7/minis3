cmake_minimum_required(VERSION 3.20)
project(minis3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS include/*.h include/*.hpp)

add_executable(minis3 ${SOURCES} ${HEADERS})
target_include_directories(minis3 PRIVATE include)


