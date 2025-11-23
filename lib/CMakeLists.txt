add_library(argparser argparser.cpp)

target_include_directories(argparser 
    PUBLIC 
        ${CMAKE_CURRENT_SOURCE_DIR}
)
