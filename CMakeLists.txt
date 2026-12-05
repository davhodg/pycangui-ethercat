# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 davhodg
#
# The helper, two ways:
#   ecat_helper       over SOEM and a real network card -- what the plugin ships
#   ecat_helper_fake  over a scripted ring -- what the tests run against
# and the C unit tests. build/build.py runs this and copies the programs into
# the plugin's bin folder.

cmake_minimum_required(VERSION 3.28)
project(pycangui_ethercat LANGUAGES C)

# The C runtime linked in (/MT), on SOEM too: the helper then runs on a computer
# without the Visual C++ Redistributable, which nobody installing a plugin should need.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

#: The SOEM release in external/SOEM, said in the helper's hello.
set(ECAT_SOEM_VERSION "2.0.1" CACHE STRING "SOEM release built against")
option(ECAT_WITH_SOEM "Build the real helper over SOEM" ON)

if(MSVC)
    set(ECAT_WARNINGS /W4 /WX /D_CRT_SECURE_NO_WARNINGS)
else()
    set(ECAT_WARNINGS -Wall -Wextra -Wpedantic -Wconversion -Werror)
endif()

# The protocol and the cycle, without the ring: shared by both helpers and the unit tests.
add_library(ecat_core STATIC helper/ecat_json.c helper/ecat_helper.c helper/ecat_cycle.c helper/ecat_os.c)
target_include_directories(ecat_core PUBLIC helper)
target_compile_options(ecat_core PRIVATE ${ECAT_WARNINGS})
if(WIN32)
    target_link_libraries(ecat_core PUBLIC winmm)   # timeBeginPeriod, where there is no high-resolution timer
else()
    find_package(Threads REQUIRED)
    target_link_libraries(ecat_core PUBLIC Threads::Threads)
endif()

set(ECAT_NET_LIBS)
if(WIN32)
    list(APPEND ECAT_NET_LIBS ws2_32)
endif()

add_executable(ecat_helper_fake helper/ecat_main.c helper/ecat_port_fake.c)
target_link_libraries(ecat_helper_fake PRIVATE ecat_core ${ECAT_NET_LIBS})
target_compile_options(ecat_helper_fake PRIVATE ${ECAT_WARNINGS})

if(ECAT_WITH_SOEM)
    set(SOEM_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
    add_subdirectory(external/SOEM EXCLUDE_FROM_ALL SYSTEM)
    add_executable(ecat_helper helper/ecat_main.c helper/ecat_port_soem.c)
    target_link_libraries(ecat_helper PRIVATE ecat_core soem ${ECAT_NET_LIBS})
    target_compile_options(ecat_helper PRIVATE ${ECAT_WARNINGS})
    target_compile_definitions(ecat_helper PRIVATE ECAT_SOEM_VERSION="${ECAT_SOEM_VERSION}")
    if(MSVC)
        # Npcap's DLLs load when first used, not at start-up: the helper starts
        # without Npcap and says so (ecat_port_check), rather than failing to run.
        target_link_options(ecat_helper PRIVATE /DELAYLOAD:wpcap.dll /DELAYLOAD:Packet.dll)
        target_link_libraries(ecat_helper PRIVATE delayimp)
    endif()
    if(MSVC AND CMAKE_C_COMPILER_ARCHITECTURE_ID STREQUAL "ARM64")
        # SOEM links Npcap's import libraries for x64 here, going by pointer
        # size, and carries none for ARM64: they are made from helper/npcap's
        # .def files and put in place of the x64 ones.
        set(ECAT_NPCAP_LIBS)
        foreach(dll wpcap Packet)
            set(lib ${CMAKE_CURRENT_BINARY_DIR}/npcap/${dll}.lib)
            add_custom_command(
                OUTPUT ${lib}
                COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/npcap
                COMMAND ${CMAKE_AR} /nologo /machine:arm64
                        /def:${CMAKE_CURRENT_SOURCE_DIR}/helper/npcap/${dll}.def /out:${lib}
                DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/helper/npcap/${dll}.def
                VERBATIM)
            list(APPEND ECAT_NPCAP_LIBS ${lib})
        endforeach()
        add_custom_target(ecat_npcap_arm64 DEPENDS ${ECAT_NPCAP_LIBS})
        get_target_property(soem_libs soem INTERFACE_LINK_LIBRARIES)
        list(FILTER soem_libs EXCLUDE REGEX "wpcap/Lib/x64/")
        set_target_properties(soem PROPERTIES INTERFACE_LINK_LIBRARIES "${soem_libs}")
        add_dependencies(ecat_helper ecat_npcap_arm64)
        target_link_libraries(ecat_helper PRIVATE ${ECAT_NPCAP_LIBS})
    endif()
endif()

enable_testing()
add_executable(test_ecat tests_c/test_ecat.c helper/ecat_port_fake.c)
target_link_libraries(test_ecat PRIVATE ecat_core)
target_compile_options(test_ecat PRIVATE ${ECAT_WARNINGS})
add_test(NAME test_ecat COMMAND test_ecat)
