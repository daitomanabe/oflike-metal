cmake_minimum_required(VERSION 3.20)
project(projectGenerator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Source files
set(SOURCES
    src/main.cpp
)

# Create executable
add_executable(projectGenerator ${SOURCES})

# macOS specific
if(APPLE)
    target_compile_options(projectGenerator PRIVATE -Wno-deprecated-declarations)
endif()

# Install
install(TARGETS projectGenerator
    RUNTIME DESTINATION ${CMAKE_SOURCE_DIR}/../
)

# Custom target for direct building
add_custom_target(build_and_install
    COMMAND ${CMAKE_COMMAND} --build . --target projectGenerator
    COMMAND ${CMAKE_COMMAND} --install . --prefix ${CMAKE_SOURCE_DIR}/../
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Building and installing projectGenerator"
)
