cmake_minimum_required(VERSION 3.20)
project(os_simulator_studio LANGUAGES CXX)

add_library(os_simulator_core
    src/deadlock.cpp
    src/input.cpp
    src/output.cpp
    src/paging.cpp
    src/scheduling.cpp
)
target_compile_features(os_simulator_core PUBLIC cxx_std_20)
target_include_directories(os_simulator_core PUBLIC src)
set_target_properties(os_simulator_core PROPERTIES CXX_EXTENSIONS OFF)

add_executable(os_sim src/main.cpp)
target_link_libraries(os_sim PRIVATE os_simulator_core)

add_executable(os_experiments src/experiments.cpp)
target_link_libraries(os_experiments PRIVATE os_simulator_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(os_sim_tests tests/tests.cpp)
    target_link_libraries(os_sim_tests PRIVATE os_simulator_core)
    add_test(NAME simulator.unit COMMAND os_sim_tests
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )

    if(UNIX)
        add_test(NAME simulator.cli
            COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_tests.sh" $<TARGET_FILE:os_sim>
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        )
    endif()
endif()
