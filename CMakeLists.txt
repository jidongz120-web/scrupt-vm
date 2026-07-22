cmake_minimum_required(VERSION 3.16)
project(scrupt_vm VERSION 1.0.0 LANGUAGES C)

option(SCRUPT_BUILD_EXAMPLE "Build the example program" ON)
option(SCRUPT_BUILD_TESTS "Build the test suite" ON)
option(SCRUPT_ENABLE_UNSAFE_MEMORY "Enable raw-address LD/ST opcodes" OFF)

add_library(scrupt_vm
    src/scrupt_vm.c
    src/scrupt_builtins.c
    src/scrupt_asm.c
)
add_library(scrupt::vm ALIAS scrupt_vm)
set_target_properties(scrupt_vm PROPERTIES EXPORT_NAME vm)
target_include_directories(scrupt_vm
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
        $<INSTALL_INTERFACE:include>
)
target_compile_features(scrupt_vm PUBLIC c_std_99)
if(SCRUPT_ENABLE_UNSAFE_MEMORY)
    target_compile_definitions(scrupt_vm PUBLIC SCR_ENABLE_UNSAFE_MEMORY=1)
endif()

if(MSVC)
    target_compile_options(scrupt_vm PRIVATE /W4)
else()
    target_compile_options(scrupt_vm PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(SCRUPT_BUILD_EXAMPLE)
    add_executable(scrupt_example example/example.c)
    target_link_libraries(scrupt_example PRIVATE scrupt::vm)
endif()

if(SCRUPT_BUILD_TESTS)
    enable_testing()
    add_executable(scrupt_tests tests/test_vm.c)
    target_link_libraries(scrupt_tests PRIVATE scrupt::vm)
    add_test(NAME scrupt_tests COMMAND scrupt_tests)
endif()

include(GNUInstallDirs)
install(TARGETS scrupt_vm EXPORT ScruptVMTargets)
install(FILES
    src/scrupt_vm.h
    src/scrupt_types.h
    src/scrupt_opcodes.h
    src/scrupt_builtins.h
    src/scrupt_asm.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(EXPORT ScruptVMTargets
    FILE ScruptVMTargets.cmake
    NAMESPACE scrupt::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ScruptVM
)
