add_library(hamarc_lib
    argparser.cpp
    archive_manager.cpp
    archive_reader.cpp
    archive_writer.cpp
    bit_reader.cpp
    bit_writer.cpp
    hamming15.cpp
)

target_include_directories(hamarc_lib 
    PUBLIC 
        ${CMAKE_CURRENT_SOURCE_DIR}/../include
)
