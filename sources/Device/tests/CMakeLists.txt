cmake_minimum_required(VERSION 3.20)

# Standalone host project: it builds only the portable part of the firmware
# together with the unit tests, and never touches the STM32Cube HAL.
#
#   cmake -S tests -B tests/build -A x64
#   cmake --build tests/build --config Debug
#   ctest --test-dir tests/build -C Debug --output-on-failure
project(DeviceTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Log.cpp uses vsprintf/sprintf
add_compile_definitions(_CRT_SECURE_NO_WARNINGS)

if (MSVC)
    # /wd5285: doctest 2.4.x specialises std::tuple for its stringification helper,
    # recent MSVC versions warn about that; harmless for a test binary.
    add_compile_options(/wd4996 /wd5285)
endif()

# Root of the firmware sources (src/defines.h, src/Utils/..., src/Device/...).
set(DEVICE_SRC "${CMAKE_CURRENT_SOURCE_DIR}/../src")

# Sources under test:
#   * pure logic modules, compiled as is
#   * Log and Commutator, which need mocks.cpp instead of HAL_PINS.cpp/Chips.cpp
add_executable(device_tests
    main.cpp
    mocks.cpp
    test_Math.cpp
    test_StringUtils.cpp
    test_RingBuffer.cpp
    test_BufferOSDP.cpp
    test_Log.cpp
    test_Commutator.cpp
    "${DEVICE_SRC}/Utils/Math.cpp"
    "${DEVICE_SRC}/Utils/StringUtils.cpp"
    "${DEVICE_SRC}/Utils/RingBuffer.cpp"
    "${DEVICE_SRC}/Utils/BufferOSDP.cpp"
    "${DEVICE_SRC}/Utils/Log.cpp"
    "${DEVICE_SRC}/Device/Commutator.cpp"
)

target_include_directories(device_tests PRIVATE
    "${DEVICE_SRC}"
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

enable_testing()

add_test(NAME device_tests COMMAND device_tests)
