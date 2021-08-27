cmake_minimum_required(VERSION 3.10)

# set the project name
project(Shonen VERSION 1.0)

# specify the C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_subdirectory(submodules/sdl)
list(APPEND EXTRA_LIBS SDL2)
list(APPEND EXTRA_INCLUDES "${PROJECT_SOURCE_DIR}/submodules/sdl")

# add the executable
add_executable(Shonen)

add_subdirectory(src)

include_directories(include)
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/submodules/sdl/include")

target_link_libraries(Shonen PUBLIC ${EXTRA_LIBS})