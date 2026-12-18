cmake_minimum_required(VERSION 3.21)
project(delcom_safety_button_target_test LANGUAGES CXX)

option(DELCOM_BUILD_HARDWARE_TEST "Build the interactive test using HIDAPI" OFF)

set(DRIVER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../delcom_safety_button")
set(DRIVER_INCLUDE "${DRIVER_DIR}/include")

enable_testing()
add_executable(delcom_driver_logic_test
    "${DRIVER_DIR}/src/driver.cpp"
    "${DRIVER_DIR}/tests/driver_test.cpp"
)
target_include_directories(delcom_driver_logic_test PRIVATE "${DRIVER_INCLUDE}")
target_compile_features(delcom_driver_logic_test PRIVATE cxx_std_17)
add_test(NAME delcom_driver_logic_test COMMAND delcom_driver_logic_test)

if(DELCOM_BUILD_HARDWARE_TEST)
    find_package(hidapi CONFIG REQUIRED)
    add_executable(delcom_safety_button_button_test
        "${DRIVER_DIR}/src/driver.cpp"
        "${DRIVER_DIR}/src/hidapi_transport.cpp"
        button_test.cpp
    )
    target_include_directories(delcom_safety_button_button_test PRIVATE "${DRIVER_INCLUDE}")
    target_compile_features(delcom_safety_button_button_test PRIVATE cxx_std_17)
    target_compile_definitions(delcom_safety_button_button_test PRIVATE DELCOM_WITH_HIDAPI)
    target_link_libraries(delcom_safety_button_button_test PRIVATE hidapi::hidapi)
endif()
