cmake_minimum_required(VERSION 3.15)
project(FlowerExchange CXX)

# C++17 standard required for structured bindings, std::optional, etc.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Source files for main application
set(SOURCES
    src/order_book.cpp
    src/matching_engine.cpp
    src/csv_reader.cpp
    src/csv_writer.cpp
    src/threaded_engine.cpp
    src/main.cpp
)

# Build main executable
add_executable(mini_exchange ${SOURCES})
target_link_libraries(mini_exchange pthread)

# Enable testing
enable_testing()

# Find Google Test
find_package(GTest QUIET)

if(GTest_FOUND)
    message(STATUS "Google Test found. Building tests...")
    
    # Test executables
    add_executable(test_order_book 
        tests/test_order_book.cpp
        src/order_book.cpp
    )
    target_link_libraries(test_order_book GTest::GTest GTest::Main pthread)
    add_test(NAME OrderBookTests COMMAND test_order_book)
    
    add_executable(test_matching_engine
        tests/test_matching_engine.cpp
        src/order_book.cpp
        src/matching_engine.cpp
    )
    target_link_libraries(test_matching_engine GTest::GTest GTest::Main pthread)
    add_test(NAME MatchingEngineTests COMMAND test_matching_engine)
    
    add_executable(test_e2e
        tests/test_e2e.cpp
        src/order_book.cpp
        src/matching_engine.cpp
        src/csv_reader.cpp
        src/csv_writer.cpp
        src/threaded_engine.cpp
    )
    target_link_libraries(test_e2e GTest::GTest GTest::Main pthread)
    add_test(NAME E2ETests COMMAND test_e2e)
else()
    message(WARNING "Google Test not found. Tests will not be built.")
    message(STATUS "To install GTest on Linux: sudo apt-get install libgtest-dev")
endif()

# Print build summary
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler flags: ${CMAKE_CXX_FLAGS}")
