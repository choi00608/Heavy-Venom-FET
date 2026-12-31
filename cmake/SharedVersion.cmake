# Source changes must trigger a new configuration even for cmake --build.
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
file(GLOB_RECURSE version_inputs CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/Source/*" "${CMAKE_SOURCE_DIR}/cmake/*"
    "${CMAKE_SOURCE_DIR}/assets/*" "${CMAKE_SOURCE_DIR}/packaging/resources/*"
    "${CMAKE_SOURCE_DIR}/vendor/*")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    ${version_inputs} "${CMAKE_SOURCE_DIR}/LICENSE" "${CMAKE_SOURCE_DIR}/scripts/versioning.py"
    "${CMAKE_SOURCE_DIR}/scripts/package.py" "${CMAKE_SOURCE_DIR}/version.json")
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/scripts/versioning.py"
    OUTPUT_VARIABLE state OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
string(JSON FET1176_VERSION GET "${state}" version)
string(JSON stamp GET "${state}" built_at_utc)
string(JSON source_id GET "${state}" fingerprint)
set(FET1176_VERSION_PLIST "<plist><dict><key>FET1176BuildUTC</key><string>${stamp}</string><key>FET1176SourceFingerprint</key><string>${source_id}</string></dict></plist>")
message(STATUS "Heavy Venom FET ${FET1176_VERSION} / ${stamp}")
