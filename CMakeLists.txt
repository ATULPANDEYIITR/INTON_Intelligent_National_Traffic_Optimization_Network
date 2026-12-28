cmake_minimum_required(VERSION 3.20)

project(INTON VERSION 1.0.0 DESCRIPTION "Intelligent National Traffic Optimization Network" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(INTON_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

include(CTest)

add_library(inton_core
    src/network.cpp
    src/resilience.cpp
    src/scenario.cpp
    src/topology.cpp
)
target_include_directories(inton_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(inton src/main.cpp)
target_link_libraries(inton PRIVATE inton_core)

if(INTON_ENABLE_SANITIZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "INTON_ENABLE_SANITIZERS requires GCC or Clang")
    endif()
    target_compile_options(inton_core PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(inton_core PUBLIC -fsanitize=address,undefined)
endif()

if(MSVC)
    target_compile_options(inton_core PRIVATE /W4 /permissive-)
    target_compile_options(inton PRIVATE /W4 /permissive-)
else()
    target_compile_options(inton_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(inton PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
    add_executable(inton_tests tests/test_network.cpp)
    target_link_libraries(inton_tests PRIVATE inton_core)
    add_executable(inton_resilience_tests tests/test_resilience.cpp)
    target_link_libraries(inton_resilience_tests PRIVATE inton_core)
    add_executable(inton_scenario_tests tests/test_scenario.cpp)
    target_link_libraries(inton_scenario_tests PRIVATE inton_core)
    add_executable(inton_topology_tests tests/test_topology.cpp)
    target_link_libraries(inton_topology_tests PRIVATE inton_core)

    if(MSVC)
        target_compile_options(inton_tests PRIVATE /W4 /permissive-)
        target_compile_options(inton_resilience_tests PRIVATE /W4 /permissive-)
        target_compile_options(inton_scenario_tests PRIVATE /W4 /permissive-)
        target_compile_options(inton_topology_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(inton_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(inton_resilience_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(inton_scenario_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(inton_topology_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME network_unit_tests COMMAND inton_tests)
    add_test(NAME resilience_unit_tests COMMAND inton_resilience_tests)
    add_test(NAME scenario_unit_tests COMMAND inton_scenario_tests)
    add_test(NAME topology_unit_tests COMMAND inton_topology_tests)
    add_test(NAME cli_demo COMMAND inton demo)
    add_test(NAME cli_validate_example COMMAND inton validate ${CMAKE_CURRENT_SOURCE_DIR}/examples/roads.csv)
    add_test(NAME cli_resilience_example COMMAND inton resilience ${CMAKE_CURRENT_SOURCE_DIR}/examples/roads.csv A E)
    add_test(NAME cli_scenario_example COMMAND inton scenario ${CMAKE_CURRENT_SOURCE_DIR}/examples/roads.csv A E 1.5)
    add_test(NAME cli_topology_example COMMAND inton topology ${CMAKE_CURRENT_SOURCE_DIR}/examples/roads.csv)
endif()

install(TARGETS inton RUNTIME DESTINATION bin)
