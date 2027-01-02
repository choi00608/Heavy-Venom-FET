# Keep the icon and its plist entry out of the AU and VST3 bundles.
function(add_standalone_icon target source)
    set(iconset "${CMAKE_CURRENT_BINARY_DIR}/${target}.iconset")
    set(icon "${CMAKE_CURRENT_BINARY_DIR}/AppIcon.icns")
    set(resize_commands)
    foreach(size 16 32 128 256 512)
        math(EXPR retina "${size} * 2")
        set(base "${iconset}/icon_${size}x${size}")
        list(APPEND resize_commands
            COMMAND /usr/bin/sips -z ${size} ${size} "${source}" --out "${base}.png"
            COMMAND /usr/bin/sips -z ${retina} ${retina} "${source}" --out "${base}@2x.png")
    endforeach()
    add_custom_command(OUTPUT "${icon}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${iconset}"
        ${resize_commands}
        COMMAND /usr/bin/iconutil -c icns "${iconset}" -o "${icon}"
        DEPENDS "${source}" "${CMAKE_CURRENT_FUNCTION_LIST_FILE}"
        VERBATIM)
    set_source_files_properties("${icon}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_sources(${target} PRIVATE "${icon}")
    # Relink and re-sign when only the sealed icon resource changes.
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${icon}")

    get_target_property(juce_plist ${target} MACOSX_BUNDLE_INFO_PLIST)
    set(plist "${CMAKE_CURRENT_BINARY_DIR}/${target}-Info.plist")
    execute_process(COMMAND /usr/bin/plutil -replace CFBundleIconFile -string AppIcon.icns
        -o "${plist}" "${juce_plist}" COMMAND_ERROR_IS_FATAL ANY)
    set_property(TARGET ${target} PROPERTY MACOSX_BUNDLE_INFO_PLIST "${plist}")
endfunction()
