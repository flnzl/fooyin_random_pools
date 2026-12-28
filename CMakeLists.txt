cmake_minimum_required(VERSION 3.19)
project(fooyin_randompools LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(Fooyin REQUIRED)

create_fooyin_plugin(
    randompools
    DEPENDS Fooyin::Core Fooyin::Gui Fooyin::Utils Qt6::Widgets
    SOURCES plugin.cpp plugin.h pools.cpp pools.h dialog.cpp dialog.h
)
create_fooyin_plugin_bundle(randompools NAME fooyin-randompools)

option(BUILD_POOL_TESTS "Build the selection tests" OFF)
if(BUILD_POOL_TESTS)
    add_executable(pooltest tests/pooltest.cpp pools.cpp)
    target_include_directories(pooltest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(pooltest PRIVATE Fooyin::Core Qt6::Core)
    enable_testing()
    add_test(NAME pooltest COMMAND pooltest)
endif()
