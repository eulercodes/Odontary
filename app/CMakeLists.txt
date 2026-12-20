set(ODONTARY_APP_SOURCES main.cpp ../resources/odontary.qrc)

if(WIN32)
    list(APPEND ODONTARY_APP_SOURCES ../resources/odontary.rc)
elseif(APPLE)
    set(ODONTARY_ICNS ${CMAKE_SOURCE_DIR}/assets/icons/app-icon.icns)
    set_source_files_properties(${ODONTARY_ICNS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    list(APPEND ODONTARY_APP_SOURCES ${ODONTARY_ICNS})
endif()

add_executable(odontary WIN32 MACOSX_BUNDLE ${ODONTARY_APP_SOURCES})
target_compile_definitions(odontary PRIVATE ODONTARY_VERSION="${PROJECT_VERSION}")
target_link_libraries(odontary PRIVATE odontary_ui)
odontary_warnings(odontary)

if(APPLE)
    set_target_properties(odontary PROPERTIES
        MACOSX_BUNDLE_BUNDLE_NAME "Odontary"
        MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.eulercodes.odontary"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_ICON_FILE "app-icon.icns")
endif()

install(TARGETS odontary
    RUNTIME DESTINATION bin
    BUNDLE DESTINATION .)
