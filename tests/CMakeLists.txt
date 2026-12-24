find_package(Qt6 ${COLORSMITH_QT_MIN_VERSION} REQUIRED COMPONENTS Test)
find_program(DBUS_RUN_SESSION dbus-run-session)

# colorsmith_add_test(<name> <library>...): tests/<name>.cpp, run through run.sh.
function(colorsmith_add_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_compile_definitions(${name} PRIVATE
        COLORSMITH_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
        COLORSMITH_PROJECT_VERSION="${PROJECT_VERSION}")
    target_link_libraries(${name} PRIVATE ${ARGN} Qt6::Test)
    if(WIN32)
        add_test(NAME ${name} COMMAND ${name})
        set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    else()
        add_test(NAME ${name} COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/run.sh $<TARGET_FILE:${name}>)
    endif()
    set_tests_properties(${name} PROPERTIES TIMEOUT 60)
endfunction()

colorsmith_add_test(tst_color_codes colorsmith_core)
colorsmith_add_test(tst_palettes colorsmith_core)
colorsmith_add_test(tst_gradient colorsmith_core)
colorsmith_add_test(tst_changelog Qt6::Core)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tst_window.cpp)
    colorsmith_add_test(tst_window colorsmith_ui ktechpit::style_testing ktechpit_apps)
endif()

if(DBUS_RUN_SESSION AND NOT WIN32)
    qt_add_executable(tst_screen_picker tst_screen_picker.cpp)
    target_link_libraries(tst_screen_picker PRIVATE colorsmith_ui Qt6::DBus Qt6::Test)
    add_test(NAME tst_screen_picker
        COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/run.sh --bus $<TARGET_FILE:tst_screen_picker>)
    set_tests_properties(tst_screen_picker PROPERTIES TIMEOUT 60)
endif()
