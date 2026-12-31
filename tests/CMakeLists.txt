function(checkd_add_test name)
    add_executable(${name} ${name}.cpp)
    target_compile_options(${name} PRIVATE -fexceptions)
    target_link_libraries(${name} PRIVATE
        checkd_core
        Qt6::Test
    )
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endfunction()

checkd_add_test(tst_sidebarlistmodel)
checkd_add_test(tst_tasklistmodel)
checkd_add_test(tst_notificationmanager)
checkd_add_test(tst_appsettings)
checkd_add_test(tst_syncmanager)

target_compile_definitions(tst_appsettings PRIVATE
    SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/.."
    $<$<STREQUAL:${CHECKD_UI},KIRIGAMI>:CHECKD_UI_KIRIGAMI>
)
target_link_libraries(tst_appsettings PRIVATE
    $<$<STREQUAL:${CHECKD_UI},KIRIGAMI>:KF6::Kirigami>
)
