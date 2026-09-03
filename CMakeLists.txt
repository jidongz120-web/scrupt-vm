cmake_minimum_required(VERSION 3.16)
project(mcu_workflow_vm VERSION 1.0.0 LANGUAGES C)

option(MCU_WORKFLOW_BUILD_EXAMPLE "Build the example program" ON)
option(MCU_WORKFLOW_BUILD_TESTS "Build the test suite" ON)
option(MCU_WORKFLOW_ENABLE_UNSAFE_MEMORY "Enable raw-address LD/ST opcodes" OFF)

add_library(mcu_workflow_vm
    src/mwvm_vm.c
    src/mwvm_builtins.c
    src/mwvm_asm.c
)
add_library(mcu_workflow::vm ALIAS mcu_workflow_vm)
set_target_properties(mcu_workflow_vm PROPERTIES EXPORT_NAME vm)
target_include_directories(mcu_workflow_vm
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
        $<INSTALL_INTERFACE:include>
)
target_compile_features(mcu_workflow_vm PUBLIC c_std_99)
if(MCU_WORKFLOW_ENABLE_UNSAFE_MEMORY)
    target_compile_definitions(mcu_workflow_vm PUBLIC MWVM_ENABLE_UNSAFE_MEMORY=1)
endif()

if(MSVC)
    target_compile_options(mcu_workflow_vm PRIVATE /W4)
else()
    target_compile_options(mcu_workflow_vm PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(MCU_WORKFLOW_BUILD_EXAMPLE)
    add_executable(mcu_workflow_example example/example.c)
    target_link_libraries(mcu_workflow_example PRIVATE mcu_workflow::vm)
endif()

if(MCU_WORKFLOW_BUILD_TESTS)
    enable_testing()
    add_executable(mcu_workflow_tests tests/test_vm.c)
    target_link_libraries(mcu_workflow_tests PRIVATE mcu_workflow::vm)
    add_test(NAME mcu_workflow_tests COMMAND mcu_workflow_tests)
endif()

include(GNUInstallDirs)
install(TARGETS mcu_workflow_vm EXPORT MCUWorkflowVMTargets)
install(FILES
    src/mwvm_vm.h
    src/mwvm_types.h
    src/mwvm_opcodes.h
    src/mwvm_builtins.h
    src/mwvm_asm.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(EXPORT MCUWorkflowVMTargets
    FILE MCUWorkflowVMTargets.cmake
    NAMESPACE mcu_workflow::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MCUWorkflowVM
)
