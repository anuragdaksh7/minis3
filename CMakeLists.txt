cmake_minimum_required(VERSION 3.20)
project(minis3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Boost REQUIRED COMPONENTS system)
find_package(libpqxx REQUIRED)
find_package(OpenSSL REQUIRED)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS include/*.h include/*.hpp)

add_executable(minis3 ${SOURCES} ${HEADERS})
target_include_directories(minis3 PRIVATE include)

target_link_libraries(minis3 PRIVATE Boost::system)
target_link_libraries(minis3 PRIVATE libpqxx::pqxx)
target_link_libraries(minis3 PRIVATE OpenSSL::Crypto)
target_link_libraries(minis3 PRIVATE ws2_32)
