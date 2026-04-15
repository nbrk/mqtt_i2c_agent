cmake_minimum_required(VERSION 3.16)
project(sensor_agent VERSION 0.1.0 LANGUAGES C)

option(CROSS_COMPILE "Cross-compiling for target" OFF)
option(BUILD_TESTS "Build unit tests" OFF)
option(ENABLE_DEBUG "Enable debug symbols and logging" ON)


if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_definitions(-DPLATFORM_LINUX)
    set(PLATFORM_DIR "linux")
elseif(CMAKE_SYSTEM_NAME STREQUAL "NetBSD")
    add_definitions(-DPLATFORM_NETBSD)
    set(PLATFORM_DIR "netbsd")
endif()

include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/platform
)


add_library(sensor_core STATIC
    # src/drivers/bme280.c
    src/drivers/bh1750.c
    platform/platform.h
    src/drivers/bh1750.c
    src/i2c.c
    include/i2c.h
    include/driver.h
    include/device.h
    src/driver.c
    src/device.c
    include/callout.h
    src/callout.c
    include/mqtt.h
    src/mqtt.c

)

target_include_directories(sensor_core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBMOSQUITTO REQUIRED libmosquitto)
target_link_libraries(sensor_core ${LIBMOSQUITTO_LIBRARIES})
target_include_directories(sensor_core PUBLIC ${LIBMOSQUITTO_INCLUDE_DIRS})

add_library(sensor_platform STATIC
    platform/${PLATFORM_DIR}/callout.c
    platform/${PLATFORM_DIR}/i2c.c
)

target_include_directories(sensor_platform PUBLIC
    ${CMAKE_SOURCE_DIR}/platform
)

add_executable(sensor_agent
    src/main.c
)

target_link_libraries(sensor_agent
    sensor_core
    sensor_platform
    pthread
    m
)

if(ENABLE_DEBUG)
    target_compile_options(sensor_agent PRIVATE -g -O0 -Wall -Wextra -Werror)
    target_compile_options(sensor_core PRIVATE -g -O0 -Wall -Wextra)
    target_compile_options(sensor_platform PRIVATE -g -O0 -Wall -Wextra)
else()
    target_compile_options(sensor_agent PRIVATE -O2 -Wall)
endif()

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

install(TARGETS sensor_agent DESTINATION bin)
install(FILES config/sensor_agent.conf DESTINATION etc)

