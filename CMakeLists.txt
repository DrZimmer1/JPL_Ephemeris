cmake_minimum_required(VERSION 3.18)
project(jpl_ephemeris VERSION 0.1.2 LANGUAGES C CXX)

option(JPL_USE_ERFA "Use full IAU 2000A/2006 nutation via ERFA" OFF)
option(JPL_BUILD_PYTHON "Build CPython extension" ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
find_package(Threads REQUIRED)

# ----------------------------------------------------------------------
# Общее ядро, независимо от языка вызывающего приложения.
add_library(jpl_core STATIC src/spk_reader.cpp src/astronomy.cpp src/batch.cpp)
target_include_directories(jpl_core PUBLIC include)
target_link_libraries(jpl_core PUBLIC Threads::Threads)
if(MSVC)
    target_compile_options(jpl_core PRIVATE /utf-8 /fp:precise)
else()
    target_compile_options(jpl_core PRIVATE -Wall -Wextra -ffp-contract=off)
endif()
if(JPL_USE_ERFA)
    find_path(ERFA_INCLUDE_DIR erfa.h REQUIRED)
    find_library(ERFA_LIBRARY NAMES erfa REQUIRED)
    target_include_directories(jpl_core PRIVATE ${ERFA_INCLUDE_DIR})
    target_link_libraries(jpl_core PUBLIC ${ERFA_LIBRARY})
    target_compile_definitions(jpl_core PRIVATE JPL_USE_ERFA)
endif()

# ----------------------------------------------------------------------
# Стабильный интерфейс C и модуль CPython.
add_library(jpl_ephemeris SHARED src/jpl_c.cpp)
target_compile_definitions(jpl_ephemeris PRIVATE JPL_BUILD_SHARED)
target_link_libraries(jpl_ephemeris PRIVATE jpl_core)
if(ANDROID)
    # Android загружает библиотеку по имени без суффикса версии SONAME.
    target_link_options(jpl_ephemeris PRIVATE
        "-Wl,-z,max-page-size=16384"
        "-Wl,-z,common-page-size=16384")
else()
    set_target_properties(jpl_ephemeris PROPERTIES VERSION 0.1.2 SOVERSION 1)
endif()
if(JPL_BUILD_PYTHON)
    find_package(Python3 COMPONENTS Interpreter Development.Module REQUIRED)
    Python3_add_library(_jpl_ephemeris MODULE WITH_SOABI bindings/python/module.cpp src/jpl_c.cpp)
    target_compile_definitions(_jpl_ephemeris PRIVATE JPL_BUILD_SHARED)
    target_link_libraries(_jpl_ephemeris PRIVATE jpl_core)
endif()
if(MSVC)
    target_compile_options(jpl_ephemeris PRIVATE /utf-8)
    if(JPL_BUILD_PYTHON)
        target_compile_options(_jpl_ephemeris PRIVATE /utf-8)
    endif()
endif()

# ----------------------------------------------------------------------
# Установка библиотеки и публичных заголовков для C/C++.
install(TARGETS jpl_ephemeris jpl_core
    RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION lib)
install(FILES include/jpl_c.h include/spk_reader.hpp include/astronomy.hpp DESTINATION include)
if(JPL_BUILD_PYTHON)
    install(TARGETS _jpl_ephemeris LIBRARY DESTINATION python RUNTIME DESTINATION python)
    install(FILES bindings/python/jpl_ephemeris.py DESTINATION python)
endif()

# ----------------------------------------------------------------------
# Отдельный потребитель C ABI и проверка неизменяемого снимка C++.
include(CTest)
if(BUILD_TESTING)
    add_executable(c_abi_smoke tests/c_abi_smoke.c)
    target_include_directories(c_abi_smoke PRIVATE include)
    target_link_libraries(c_abi_smoke PRIVATE jpl_ephemeris)
    add_test(NAME c_abi_smoke COMMAND c_abi_smoke)
    add_executable(context_snapshot tests/context_snapshot.cpp)
    target_link_libraries(context_snapshot PRIVATE jpl_core)
endif()
