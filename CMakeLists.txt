cmake_minimum_required(VERSION 3.20)

project(INTON VERSION 1.0.0 DESCRIPTION "Intelligent National Traffic Optimization Network" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

add_library(inton_core
    src/network.cpp
    src/scenario.cpp
    src/analytics.cpp
)
target_include_directories(inton_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(inton src/main.cpp)
target_link_libraries(inton PRIVATE inton_core)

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
    if(MSVC)
        target_compile_options(inton_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(inton_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME network_unit_tests COMMAND inton_tests)
    add_test(NAME cli_demo COMMAND inton demo)
    add_test(NAME cli_validate_example COMMAND inton validate ${CMAKE_CURRENT_SOURCE_DIR}/examples/roads.csv)

    add_executable(inton_scenario_tests tests/test_scenario.cpp)
    target_link_libraries(inton_scenario_tests PRIVATE inton_core)
    if(MSVC)
        target_compile_options(inton_scenario_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(inton_scenario_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(
        NAME scenario_unit_tests
        COMMAND inton_scenario_tests
            ${CMAKE_CURRENT_SOURCE_DIR}/examples/scenarios/peak-hour.csv
            ${CMAKE_CURRENT_SOURCE_DIR}/examples/roads.csv
    )
    add_test(
        NAME cli_compare_example
        COMMAND inton compare
            ${CMAKE_CURRENT_SOURCE_DIR}/examples/roads.csv
            ${CMAKE_CURRENT_SOURCE_DIR}/examples/scenarios/peak-hour.csv
            A E
    )

    add_executable(inton_analytics_tests tests/test_analytics.cpp)
    target_link_libraries(inton_analytics_tests PRIVATE inton_core)
    if(MSVC)
        target_compile_options(inton_analytics_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(inton_analytics_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME analytics_unit_tests COMMAND inton_analytics_tests)
    add_test(
        NAME cli_insights_example
        COMMAND inton insights ${CMAKE_CURRENT_SOURCE_DIR}/examples/roads.csv 3
    )
endif()

install(TARGETS inton RUNTIME DESTINATION bin)
