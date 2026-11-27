cmake_minimum_required(VERSION 3.15...3.31)

project(SimpleBoostAsioSockets
    VERSION 0.1.0
    DESCRIPTION "Simple wrapper classes around common Boost ASIO socket interfaces."
    LANGUAGES CXX)

# Set build type to Release if not already set
#if(NOT CMAKE_BUILD_TYPE)
#    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
#endif()
#message(STATUS "CMAKE_BUILD_TYPE: ${CMAKE_BUILD_TYPE}")

# Set project wide settings
#add_library(cxx_setup INTERFACE)
#target_compile_options(cxx_setup INTERFACE -Wall -Wpedantic -Wextra)
#target_compile_features(cxx_setup INTERFACE cxx_std_17)
#target_include_directories(cxx_setup INTERFACE ${PROJECT_SOURCE_DIR})

# Asio is header only, and Boost 1.89 dropped the boost_system library it once linked
find_package(Boost 1.71.0 REQUIRED)
find_package(Threads REQUIRED)

include_directories(include)

set(LIBRARY_NAME "BoostSocketWrappers")
set(INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
file(GLOB_RECURSE SRC_FILES src/*.cpp include/*.h)

add_library(${LIBRARY_NAME} STATIC ${SRC_FILES})
#add_library(${LIBRARY_NAME} SHARED ${SRC_FILES})

# Position independent, so it can be linked into shared libraries such as ROS 2 components and nodelets
set_target_properties(${LIBRARY_NAME} PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Public, as the headers use C++17
target_compile_features(${LIBRARY_NAME} PUBLIC cxx_std_17)

target_include_directories(${LIBRARY_NAME} PUBLIC ${INCLUDE_DIR})

target_link_libraries(${LIBRARY_NAME} PUBLIC Boost::headers Threads::Threads)
#target_link_libraries(${LIBRARY_NAME} PUBLIC cxx_setup Boost::headers Threads::Threads)

option(BUILD_BoostSocketWrappers_TESTS "Build the tests, which need GoogleTest" OFF)
if(BUILD_BoostSocketWrappers_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Installed only when built on its own, not into the install of a project that fetches it
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    install(TARGETS ${LIBRARY_NAME})
    install(DIRECTORY ${INCLUDE_DIR}/ DESTINATION include/${LIBRARY_NAME} FILES_MATCHING PATTERN "*.h*")
endif()
