cmake_minimum_required(VERSION 3.16)

project(DavideScript VERSION 3.0.0 LANGUAGES CXX)

add_executable(DavideScript davidescript.cpp)
target_compile_features(DavideScript PRIVATE cxx_std_17)

if(WIN32)
    target_link_libraries(DavideScript PRIVATE ws2_32)
endif()

if(MSVC)
    target_compile_options(DavideScript PRIVATE /W4 /utf-8)
else()
    target_compile_options(DavideScript PRIVATE -Wall -Wextra -pedantic)
endif()

install(TARGETS DavideScript RUNTIME DESTINATION bin)

enable_testing()
add_test(NAME DavideScriptVersion COMMAND DavideScript --version)
