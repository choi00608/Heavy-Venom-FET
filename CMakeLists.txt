cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
include(cmake/SharedVersion.cmake)
project(FET1176 VERSION ${FET1176_VERSION} LANGUAGES C CXX)
set(PRODUCT_TITLE "Heavy Venom FET")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_subdirectory(vendor/JUCE-9.0.5)
juce_add_binary_data(MintRackArt NAMESPACE RackArt HEADER_NAME RackArt.h SOURCES assets/MintRack.png)
juce_add_plugin(FET1176
    COMPANY_NAME "WhiteSnake Studios" PRODUCT_NAME "${PRODUCT_TITLE}"
    BUNDLE_ID "studio.whitesnake.fet1176"
    PLUGIN_MANUFACTURER_CODE Wsst PLUGIN_CODE Fet7
    PLIST_TO_MERGE "${FET1176_VERSION_PLIST}"
    FORMATS AU VST3 Standalone
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx Dynamics COPY_PLUGIN_AFTER_BUILD FALSE
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "${PRODUCT_TITLE} processes the live input of your audio interface.")
if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    include(cmake/StandaloneIcon.cmake)
    add_standalone_icon(FET1176_Standalone "${CMAKE_CURRENT_SOURCE_DIR}/assets/HeavyVenomFETIcon.png")
endif()
target_sources(FET1176 PRIVATE Source/Processor.cpp Source/Editor.cpp)
target_compile_definitions(FET1176 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(FET1176 PRIVATE MintRackArt juce::juce_audio_utils juce::juce_recommended_config_flags)
set(product_notices
    "${CMAKE_SOURCE_DIR}/LICENSE"
    "${CMAKE_SOURCE_DIR}/packaging/resources/THIRD-PARTY-LICENSES.txt"
    "${CMAKE_SOURCE_DIR}/packaging/resources/AGPL-3.0.txt")
set(juce_notice "${CMAKE_SOURCE_DIR}/vendor/JUCE-9.0.5/LICENSE.md")
foreach(t FET1176_AU FET1176_VST3 FET1176_Standalone)
    set_property(TARGET ${t} APPEND PROPERTY LINK_DEPENDS ${product_notices} "${juce_notice}")
    add_custom_command(TARGET ${t} POST_BUILD
        COMMAND /usr/bin/lipo "$<TARGET_FILE:${t}>" -verify_arch arm64
        COMMAND /usr/bin/lipo "$<TARGET_FILE:${t}>" -verify_arch x86_64
        COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_BUNDLE_DIR:${t}>/Contents/Resources"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${product_notices} "$<TARGET_BUNDLE_DIR:${t}>/Contents/Resources"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${juce_notice}" "$<TARGET_BUNDLE_DIR:${t}>/Contents/Resources/JUCE-LICENSE.md"
        COMMAND /usr/bin/codesign --force --sign - --timestamp=none "$<TARGET_BUNDLE_DIR:${t}>"
        COMMAND /usr/bin/codesign --verify --deep --strict "$<TARGET_BUNDLE_DIR:${t}>" VERBATIM)
endforeach()
juce_add_console_app(HostCheck PRODUCT_NAME "HostCheck")
target_sources(HostCheck PRIVATE tests/Host.cpp)
target_compile_definitions(HostCheck PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_AU=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(HostCheck PRIVATE juce::juce_audio_utils)
enable_testing()
add_test(NAME notices COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/test_notices.py"
    "$<TARGET_BUNDLE_DIR:FET1176_AU>" "$<TARGET_BUNDLE_DIR:FET1176_VST3>" "$<TARGET_BUNDLE_DIR:FET1176_Standalone>")
add_executable(DspCheck tests/Dsp.cpp)
add_test(NAME dynamics COMMAND DspCheck)
add_executable(SidechainCheck tests/Sidechain.cpp)
add_test(NAME sidechain COMMAND SidechainCheck)
add_executable(Preview tests/Preview.cpp)
add_executable(PresetCheck tests/Presets.cpp)
add_executable(ExternalCheck tests/External.cpp)
foreach(check Preview PresetCheck ExternalCheck)
    target_link_libraries(${check} PRIVATE FET1176)
    target_include_directories(${check} PRIVATE vendor/JUCE-9.0.5/modules)
    target_compile_definitions(${check} PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
endforeach()
add_test(NAME presets COMMAND PresetCheck)
add_test(NAME external COMMAND ExternalCheck)
add_test(NAME versioning COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/test_versioning.py")
