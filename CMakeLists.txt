cmake_minimum_required(VERSION 3.24)
project(PeripheralLinkContract VERSION 0.1.1 LANGUAGES C)

option(PL_CONTRACT_BUILD_TESTS "Build PeripheralLink-Contract conformance tests" ON)
option(PL_CONTRACT_BUILD_FUZZ  "Build libFuzzer fuzz target (Clang only)" OFF)

add_library(peripherallink_contract STATIC
    src/pl_contract_wire.c
)
add_library(PeripheralLink::Contract ALIAS peripherallink_contract)

target_include_directories(peripherallink_contract
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(peripherallink_contract PUBLIC c_std_11)
set_target_properties(peripherallink_contract PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(peripherallink_contract PRIVATE /W4 /WX /permissive-)
else()
    target_compile_options(peripherallink_contract PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion)
endif()

if(PL_CONTRACT_BUILD_TESTS)
    enable_testing()
    add_executable(test_contract tests/test_contract.c)
    target_link_libraries(test_contract PRIVATE peripherallink_contract)
    target_include_directories(test_contract PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/vectors)
    if(MSVC)
        target_compile_options(test_contract PRIVATE /W4 /WX)
    else()
        target_compile_options(test_contract PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME contract_conformance COMMAND test_contract)
endif()

if(PL_CONTRACT_BUILD_FUZZ AND CMAKE_C_COMPILER_ID MATCHES "Clang")
    target_compile_options(peripherallink_contract PRIVATE -fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_executable(fuzz_contract tests/fuzz_contract.c)
    target_link_libraries(fuzz_contract PRIVATE peripherallink_contract)
    target_compile_options(fuzz_contract PRIVATE -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    target_link_options(fuzz_contract PRIVATE -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all)
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(TARGETS peripherallink_contract
    EXPORT PeripheralLinkContractTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES vectors/conformance_vectors.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/pl_contract)
install(EXPORT PeripheralLinkContractTargets
    FILE PeripheralLinkContractTargets.cmake
    NAMESPACE PeripheralLink::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/PeripheralLinkContract
)
configure_package_config_file(
    cmake/PeripheralLinkContractConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/PeripheralLinkContractConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/PeripheralLinkContract
)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/PeripheralLinkContractConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/PeripheralLinkContractConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/PeripheralLinkContractConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/PeripheralLinkContract
)
