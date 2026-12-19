cmake_minimum_required(VERSION 3.20)
project(expanded_quick_select VERSION 2.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(CTest)

add_library(expanded_quick_select_core STATIC src/banks.cpp src/slot_store.cpp src/sessions.cpp)
target_include_directories(expanded_quick_select_core PUBLIC include)

if(BUILD_TESTING)
    # Keep the smoke test tied to the packaged manifest instead of a
    # hardcoded development version. Still catches mismatched native identity.
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/openrac-mod.json")
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/openrac-mod.json" eqs_manifest)
    string(JSON eqs_manifest_id GET "${eqs_manifest}" id)
    string(JSON eqs_manifest_version GET "${eqs_manifest}" version)
    add_executable(test_smoke tests/test_smoke.cpp)
    target_include_directories(test_smoke PRIVATE include)
    target_compile_definitions(test_smoke PRIVATE
        EQS_EXPECTED_ID="${eqs_manifest_id}"
        EQS_EXPECTED_VERSION="${eqs_manifest_version}")
    add_test(NAME smoke COMMAND test_smoke)

    add_executable(test_banks tests/test_banks.cpp)
    target_link_libraries(test_banks PRIVATE expanded_quick_select_core)
    add_test(NAME banks COMMAND test_banks)

    add_executable(test_slot_store tests/test_slot_store.cpp)
    target_link_libraries(test_slot_store PRIVATE expanded_quick_select_core)
    add_test(NAME slot_store COMMAND test_slot_store)

    add_executable(test_rac2_input tests/test_rac2_input.cpp)
    target_include_directories(test_rac2_input PRIVATE include)
    target_link_libraries(test_rac2_input PRIVATE expanded_quick_select_core)
    add_test(NAME rac2_input COMMAND test_rac2_input)

    add_executable(test_sessions tests/test_sessions.cpp)
    target_link_libraries(test_sessions PRIVATE expanded_quick_select_core)
    add_test(NAME sessions COMMAND test_sessions)
    add_executable(test_rac2_weapons tests/test_rac2_weapons.cpp)
    target_link_libraries(test_rac2_weapons PRIVATE expanded_quick_select_core)
    add_test(NAME rac2_weapons COMMAND test_rac2_weapons)
    add_executable(test_service_abi tests/test_service_abi.cpp)
    target_include_directories(test_service_abi PRIVATE include)
    add_test(NAME service_abi COMMAND test_service_abi)
endif()

option(BUILD_OPENRAC_MOD "Build the native OpenRAC plugin (requires Mod SDK 1.42+)" ON)
if(BUILD_OPENRAC_MOD)
    if(NOT OpenRACMod_DIR)
        if(DEFINED OPENRAC_SDK)
            set(OpenRACMod_DIR "${OPENRAC_SDK}/cmake")
        elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sdk.lock")
            file(READ "${CMAKE_CURRENT_SOURCE_DIR}/sdk.lock" lock)
            string(JSON sdk_version GET "${lock}" version)
            set(OpenRACMod_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.sdk/openrac-mod-sdk-${sdk_version}/cmake")
        endif()
    endif()
    # Build against SDK 1.42. Runtime services and image overlays are optional.
    find_package(OpenRACMod 1.42 REQUIRED)
    openrac_add_mod(expanded_quick_select
        MANIFEST openrac-mod.json
        SOURCES src/mod.cpp src/rac2.cpp)
    target_link_libraries(expanded_quick_select PRIVATE expanded_quick_select_core)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(FONT_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated-fonts")
    file(MAKE_DIRECTORY "${FONT_DIR}")
    file(REMOVE "${FONT_DIR}/nativeplus_fonts_generated.h" "${FONT_DIR}/oxanium-OFL.txt")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_fonts.py"
        --output "${FONT_DIR}/nativeplus_fonts_generated.h" RESULT_VARIABLE FONT_RESULT)
    if(NOT FONT_RESULT EQUAL 0 OR NOT EXISTS "${FONT_DIR}/oxanium-OFL.txt")
        message(FATAL_ERROR "EQS Oxanium generation failed")
    endif()
    target_include_directories(expanded_quick_select PRIVATE "${FONT_DIR}")
    get_target_property(eqs_package expanded_quick_select OPENRAC_MOD_PACKAGE_DIR)
    configure_file("${FONT_DIR}/oxanium-OFL.txt" "${eqs_package}/LICENSE.Oxanium-OFL.txt" COPYONLY)
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/LICENSE.font-generator-GPL-3.0.txt"
        "${eqs_package}/LICENSE.font-generator-GPL-3.0.txt" COPYONLY)
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
        "${eqs_package}/LICENSE.THIRD_PARTY_NOTICES.md" COPYONLY)

    # openrac_add_mod copies only the plugin, manifest, README and LICENSE.
    # The SDK packager validates the manifest's "touch" assets in the
    # package directory, so copy our touch JSON/SVGs on every build (even
    # when only an icon changes and the native library is already up to date).
    add_custom_target(expanded_quick_select_touch_assets ALL
        COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/touch"
            "${CMAKE_BINARY_DIR}/package/expanded_quick_select/touch"
        DEPENDS expanded_quick_select
        COMMENT "Adding Quick Select touch buttons to the mod package"
        VERBATIM)
endif()
