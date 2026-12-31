add_library(checkd_core STATIC
    databasemanager.cpp
    databasemanager.h
    sidebarlistmodel.cpp
    sidebarlistmodel.h
    tasklistmodel.cpp
    tasklistmodel.h
    taskschedule.h
    taskfilterproxymodel.cpp
    taskfilterproxymodel.h
    systemtray.cpp
    systemtray.h
    notificationmanager.cpp
    notificationmanager.h
    appsettings.cpp
    appsettings.h
    secretstore.cpp
    secretstore.h
    googleauth.cpp
    googleauth.h
    googlecalendarservice.cpp
    googlecalendarservice.h
    syncmanager.cpp
    syncmanager.h
)

target_include_directories(checkd_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_options(checkd_core PRIVATE
    -fexceptions
)

target_link_libraries(checkd_core PUBLIC
    Qt6::Core
    Qt6::Quick
    Qt6::Qml
    Qt6::Gui
    Qt6::QuickControls2
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
    Qt6::DBus
    asyncsql
)

if(CHECKD_UI STREQUAL "KIRIGAMI")
    target_link_libraries(checkd_core PUBLIC
        KF6::I18n
        KF6::StatusNotifierItem
        KF6::Notifications
    )

    add_executable(checkd)

    ecm_add_qml_module(checkd
        URI
        org.checkd
    )

    target_sources(checkd
        PRIVATE
        main.cpp
    )

    target_compile_options(checkd
        PRIVATE
        -fexceptions
    )

    ecm_target_qml_sources(checkd
        SOURCES
        kirigami/Main.qml
        kirigami/SidebarView.qml
        kirigami/SidebarListDelegate.qml
        kirigami/ColorPickerPopup.qml
        kirigami/TaskListPage.qml
        kirigami/TaskItemDelegate.qml
        kirigami/RepeatDialog.qml
        kirigami/SettingsCard.qml
        kirigami/ApplicationSettingsCard.qml
        kirigami/GoogleSyncSettingsCard.qml
        kirigami/GeneralSettingsPage.qml
    )

    target_link_libraries(checkd
        PRIVATE
        checkd_core
        KF6::CoreAddons
        KF6::IconThemes
    )

    install(TARGETS checkd ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})

    # Maintain symlinks to compiled QML module for qmllint and QML language server (qmlls)
    execute_process(COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/bin/org")
    execute_process(COMMAND ${CMAKE_COMMAND} -E create_symlink "${CMAKE_BINARY_DIR}/bin/org" "${CMAKE_SOURCE_DIR}/org")
    execute_process(COMMAND ${CMAKE_COMMAND} -E create_symlink "${CMAKE_BINARY_DIR}/bin/org" "${CMAKE_CURRENT_SOURCE_DIR}/kirigami/org")

    add_custom_command(TARGET checkd POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E create_symlink "${CMAKE_BINARY_DIR}/bin/org" "${CMAKE_SOURCE_DIR}/org"
        COMMAND ${CMAKE_COMMAND} -E create_symlink "${CMAKE_BINARY_DIR}/bin/org" "${CMAKE_CURRENT_SOURCE_DIR}/kirigami/org"
        COMMENT "Updating QML module symlinks for qmllint / qmlls"
    )
elseif(CHECKD_UI STREQUAL "QT")
    if(COMMAND qt_policy)
        qt_policy(SET QTP0001 NEW)
        qt_policy(SET QTP0004 NEW)
    endif()

    qt_add_executable(checkd
        main.cpp
    )

    set_source_files_properties(qml/Theme.qml PROPERTIES
        QT_QML_SINGLETON_TYPE TRUE
    )

    qt_add_qml_module(checkd
        URI org.checkd.qt
        VERSION 1.0
        NO_IMPORT_SCAN
        QML_FILES
            qml/Theme.qml
            qml/HoverToolTip.qml
            qml/EmptyState.qml
            qml/ActionTextField.qml
            qml/ColorPickerPopup.qml
            qml/SidebarListDelegate.qml
            qml/SidebarView.qml
            qml/DateTimePickerPopup.qml
            qml/RepeatDialog.qml
            qml/TaskItemDelegate.qml
            qml/TaskListPage.qml
            qml/SettingsCard.qml
            qml/FormSwitchCard.qml
            qml/ApplicationSettingsCard.qml
            qml/GoogleSyncSettingsCard.qml
            qml/GeneralSettingsTab.qml
            qml/SettingsDialog.qml
            qml/AboutDialog.qml
            qml/Main.qml
    )

    qt_add_resources(checkd "checkd_icons"
        PREFIX "/icons"
        BASE "${CMAKE_SOURCE_DIR}/icons/128x128/apps"
        FILES
            "${CMAKE_SOURCE_DIR}/icons/128x128/apps/com.kumar.checkd.png"
    )

    target_compile_options(checkd
        PRIVATE
        -fexceptions
    )

    target_link_libraries(checkd
        PRIVATE
        checkd_core
    )

    install(TARGETS checkd RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
