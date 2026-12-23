# =============================================================
# TcrSdk - Linux platform configuration
# =============================================================
# Link prebuilt libTcrSdk.so, set $ORIGIN rpath and copy the shared
# libraries next to the executable.
# Expected layout under third_party/TcrSdk:
#   include/tcr_c_api.h, include/tcr_types.h, ...
#   linux/lib/libTcrSdk.so (and any dependency .so files)
# =============================================================

set(TCRSDK_DIR "${TCRSDK_BASE_DIR}/linux")

target_include_directories(${PROJECT_NAME} PRIVATE
    ${TCRSDK_BASE_DIR}/include
)

file(GLOB TCRSDK_SO_FILES "${TCRSDK_DIR}/lib/libTcrSdk*.so*")
if(NOT TCRSDK_SO_FILES)
    message(FATAL_ERROR "TcrSdk shared library not found in ${TCRSDK_DIR}/lib/")
endif()

if(TCRSDK_LIB)
    # allow overriding via -DTCRSDK_LIB=/path/to/libTcrSdk.so
elseif(EXISTS "${TCRSDK_DIR}/lib/libTcrSdk.so")
    set(TCRSDK_LIB "${TCRSDK_DIR}/lib/libTcrSdk.so")
else()
    list(GET TCRSDK_SO_FILES 0 TCRSDK_LIB)
endif()

message(STATUS "Using TcrSdk shared library: ${TCRSDK_LIB}")

target_link_libraries(${PROJECT_NAME} PRIVATE ${TCRSDK_LIB})

set_target_properties(${PROJECT_NAME} PROPERTIES
    BUILD_RPATH "$ORIGIN"
    INSTALL_RPATH "$ORIGIN"
)

foreach(so_file ${TCRSDK_SO_FILES})
    get_filename_component(so_name ${so_file} NAME)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${so_file}"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/${so_name}"
        COMMENT "Copying ${so_name} to output directory"
        VERBATIM
    )
endforeach()
