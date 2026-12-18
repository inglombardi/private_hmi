cmake_minimum_required(VERSION 3.16)
project(delcom_safety_button LANGUAGES CXX)

option(DELCOM_ENABLE_HIDAPI "Build the hidapi USB transport" ON)
option(DELCOM_BUILD_TESTS "Build offline driver validation" ON)

add_library(delcom_safety_button
    src/driver.cpp
    src/hidapi_transport.cpp
)
target_include_directories(delcom_safety_button PUBLIC include)
target_compile_features(delcom_safety_button PUBLIC cxx_std_17)

if(DELCOM_ENABLE_HIDAPI)
    find_path(HIDAPI_INCLUDE_DIR NAMES hidapi/hidapi.h hidapi.h REQUIRED)
    find_library(HIDAPI_LIBRARY NAMES hidapi hidapi-hidraw hidapi-libusb REQUIRED)
    target_include_directories(delcom_safety_button PRIVATE ${HIDAPI_INCLUDE_DIR})
    target_link_libraries(delcom_safety_button PRIVATE ${HIDAPI_LIBRARY})
    target_compile_definitions(delcom_safety_button PRIVATE DELCOM_WITH_HIDAPI)
endif()

if(DELCOM_BUILD_TESTS)
    enable_testing()
    add_executable(delcom_safety_button_test tests/driver_test.cpp src/driver.cpp)
    target_include_directories(delcom_safety_button_test PRIVATE include)
    target_compile_features(delcom_safety_button_test PRIVATE cxx_std_17)
    add_test(NAME delcom_safety_button_test COMMAND delcom_safety_button_test)
endif()
