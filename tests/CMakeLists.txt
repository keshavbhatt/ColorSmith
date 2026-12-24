find_package(Qt6 REQUIRED COMPONENTS Test)
find_program(DBUS_RUN_SESSION dbus-run-session)

function(colorsmith_add_test name)
    add_executable(${name} ${name}.cpp ${ARGN})
    target_include_directories(${name} PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_compile_definitions(${name} PRIVATE
        COLORSMITH_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
        COLORSMITH_PROJECT_VERSION="${PROJECT_VERSION}")
    target_link_libraries(${name} PRIVATE Qt6::Gui Qt6::DBus Qt6::Test)
endfunction()

colorsmith_add_test(tst_color_logic ${CMAKE_SOURCE_DIR}/src/ColorLogic.cpp)
add_test(NAME tst_color_logic COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/run.sh $<TARGET_FILE:tst_color_logic>)

colorsmith_add_test(tst_changelog)
add_test(NAME tst_changelog COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/run.sh $<TARGET_FILE:tst_changelog>)

colorsmith_add_test(tst_screen_picker
    ${CMAKE_SOURCE_DIR}/src/ScreenPicker.cpp ${CMAKE_SOURCE_DIR}/include/ScreenPicker.h)
if(DBUS_RUN_SESSION)
    add_test(NAME tst_screen_picker
        COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/run.sh --bus $<TARGET_FILE:tst_screen_picker>)
    set_tests_properties(tst_screen_picker PROPERTIES TIMEOUT 60)
endif()
