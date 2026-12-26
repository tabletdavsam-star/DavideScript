cmake_minimum_required(VERSION 3.22.1)
project(DavideScriptAndroid LANGUAGES CXX)

add_library(davidescript_engine SHARED
    davidescript.cpp
    android_jni.cpp
)
target_compile_features(davidescript_engine PRIVATE cxx_std_17)
target_compile_definitions(davidescript_engine PRIVATE DAVIDESCRIPT_NO_MAIN)
target_compile_options(davidescript_engine PRIVATE -Wall -Wextra -Wno-unused-parameter)
