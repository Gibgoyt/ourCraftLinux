cmake_minimum_required(VERSION 3.16)
project(raudio)

add_library(raudio)
target_sources(raudio PRIVATE src/raudio.c)
target_include_directories(raudio PUBLIC include)

# Force C17 standard to avoid C23 keyword conflicts (false/true)
set_property(TARGET raudio PROPERTY C_STANDARD 17)
set_property(TARGET raudio PROPERTY C_STANDARD_REQUIRED ON)