cmake_minimum_required(VERSION 3.21)

project(colorsmith
    VERSION 1.2.0
    DESCRIPTION "Color picker and palette maker"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

option(BUILD_TESTING "Build tests" OFF)
option(COLORSMITH_DEBUG_HOOKS "Open and grab windows from the environment (development)" OFF)
option(COLORSMITH_WERROR "Treat warnings as errors" OFF)

set(COLORSMITH_QT_MIN_VERSION 6.11)
find_package(Qt6 ${COLORSMITH_QT_MIN_VERSION} REQUIRED COMPONENTS Core Gui Widgets DBus Network Svg)

if(MSVC)
    add_compile_options(/utf-8)
endif()

# The shared look and the "More apps" list, both kept as git subtrees: change them in their own
# repositories, never here.
add_subdirectory(libs/ktechpit-style)
add_subdirectory(libs/KtechpitApps)

function(colorsmith_target name)
    target_compile_definitions(${name} PRIVATE
        QT_NO_CAST_FROM_ASCII
        QT_NO_CAST_TO_ASCII
        QT_NO_CAST_FROM_BYTEARRAY
        QT_NO_KEYWORDS
        QT_NO_FOREACH
    )
    if(MSVC)
        target_compile_options(${name} PRIVATE /W4 /permissive- $<$<BOOL:${COLORSMITH_WERROR}>:/WX>)
    else()
        target_compile_options(${name} PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wnon-virtual-dtor
            -Wold-style-cast -Woverloaded-virtual $<$<BOOL:${COLORSMITH_WERROR}>:-Werror>)
    endif()
endfunction()

# What the app knows about colors, palettes and gradients, without a window.
qt_add_library(colorsmith_core STATIC
    src/core/color_codes.cpp src/core/color_codes.h
    src/core/color_names.cpp src/core/color_names.h
    src/core/gradient.cpp src/core/gradient.h
    src/core/image_colors.cpp src/core/image_colors.h
    src/core/palette.cpp src/core/palette.h
    src/core/palette_store.cpp src/core/palette_store.h
    src/core/settings.cpp src/core/settings.h
)
target_include_directories(colorsmith_core PUBLIC src)
target_link_libraries(colorsmith_core PUBLIC Qt6::Core Qt6::Gui)
colorsmith_target(colorsmith_core)
qt_add_resources(colorsmith_core colorsmith_core_data
    PREFIX /
    BASE resources
    FILES resources/standard-html-colors.json
)

# The window, and what it asks of the desktop.
file(GLOB COLORSMITH_UI_SOURCES CONFIGURE_DEPENDS src/ui/*.cpp src/ui/*.h src/platform/*.cpp src/platform/*.h)
qt_add_library(colorsmith_ui STATIC ${COLORSMITH_UI_SOURCES})
target_compile_definitions(colorsmith_ui PRIVATE COLORSMITH_VERSION="${PROJECT_VERSION}")
target_link_libraries(colorsmith_ui
    PUBLIC colorsmith_core ktechpit::style Qt6::Widgets
    PRIVATE ktechpit_apps Qt6::DBus
)
colorsmith_target(colorsmith_ui)
qt_add_resources(colorsmith_ui colorsmith_ui_data
    PREFIX /
    BASE resources
    FILES resources/icons/colorsmith.svg
)
qt_add_resources(colorsmith_ui colorsmith_changelog
    PREFIX /
    FILES CHANGELOG.md
)

qt_add_executable(${PROJECT_NAME} WIN32 src/main.cpp)
target_compile_definitions(${PROJECT_NAME} PRIVATE COLORSMITH_VERSION="${PROJECT_VERSION}")
target_link_libraries(${PROJECT_NAME} PRIVATE colorsmith_ui ktechpit_apps)
colorsmith_target(${PROJECT_NAME})
if(WIN32)
    enable_language(RC)
    configure_file(packaging/windows/colorsmith.rc.in colorsmith.rc @ONLY)
    target_sources(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/colorsmith.rc")
endif()

if(COLORSMITH_DEBUG_HOOKS)
    target_sources(${PROJECT_NAME} PRIVATE src/debug_hooks.cpp src/debug_hooks.h)
    target_compile_definitions(${PROJECT_NAME} PRIVATE COLORSMITH_DEBUG_HOOKS)
endif()

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()

# Installation
include(GNUInstallDirs)

# Install binary
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Install desktop file
install(FILES dist/linux/com.ktechpit.colorsmith.desktop
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications
)

# Install AppStream metadata
install(FILES dist/linux/com.ktechpit.colorsmith.metainfo.xml
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/metainfo
)

# Install icons (if available)
if(EXISTS ${CMAKE_SOURCE_DIR}/resources/icons/colorsmith.svg)
    install(FILES resources/icons/colorsmith.svg
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps
        RENAME com.ktechpit.colorsmith.svg
    )
endif()

install(DIRECTORY dist/linux/icons/hicolor
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons
)

# Install translation files if any exist
file(GLOB TRANSLATION_FILES resources/translations/*.qm)
if(TRANSLATION_FILES)
    install(FILES ${TRANSLATION_FILES}
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/colorsmith/translations
    )
endif()

# Install documentation
install(FILES
    ${CMAKE_SOURCE_DIR}/README.md
    ${CMAKE_SOURCE_DIR}/LICENSE
    DESTINATION ${CMAKE_INSTALL_DOCDIR}
    OPTIONAL
)


# Uninstall target
if(NOT TARGET uninstall)
    configure_file(
        "${CMAKE_SOURCE_DIR}/cmake/cmake_uninstall.cmake.in"
        "${CMAKE_BINARY_DIR}/cmake_uninstall.cmake"
        IMMEDIATE @ONLY
    )

    add_custom_target(uninstall
        COMMAND ${CMAKE_COMMAND} -P ${CMAKE_BINARY_DIR}/cmake_uninstall.cmake
    )
endif()

# Print configuration summary
message(STATUS "")
message(STATUS "ColorSmith Configuration Summary:")
message(STATUS "  Version: ${PROJECT_VERSION}")
message(STATUS "  Install prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "")
