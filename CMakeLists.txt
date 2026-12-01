cmake_minimum_required(VERSION 3.21)
project(wsl2_runtime LANGUAGES CXX)

add_executable(runtime src/main.cpp)
target_compile_features(runtime PRIVATE cxx_std_20)
set_target_properties(runtime PROPERTIES CXX_EXTENSIONS OFF)

include(CTest)
if(BUILD_TESTING)
  add_test(NAME bootstrap COMMAND runtime)
endif()
