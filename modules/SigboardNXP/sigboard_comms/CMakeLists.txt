cmake_minimum_required(VERSION 3.10)

# set the project name
project(sigboard_comms VERSION 0.1)
# specify the C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# add the executable
add_library(sigboard_comms STATIC)
ev_register_library_target(sigboard_comms)
target_sources(sigboard_comms
    PRIVATE
        evSerial.cpp
)

target_include_directories(sigboard_comms
    PUBLIC
        "${PROJECT_BINARY_DIR}"
)

target_link_libraries(sigboard_comms
    PUBLIC
        date::date-tz
    PRIVATE
        Pal::Sigslot
        everest::framework
)
