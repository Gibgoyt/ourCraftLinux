cmake_minimum_required(VERSION 3.16)
project(glad)

add_library(glad)
target_sources(glad PRIVATE src/glad.c)
target_include_directories(glad PUBLIC include)

# Linux-specific OpenGL linking
if(UNIX AND NOT APPLE)
    find_package(OpenGL REQUIRED)
    target_link_libraries(glad PUBLIC ${OPENGL_LIBRARIES})
    target_link_libraries(glad PUBLIC dl)
endif()