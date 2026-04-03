cmake_minimum_required(VERSION 3.20)

# ─── Resources ────────────────────────────────────────────────────────────────
qt_add_resources(BB_RESOURCES
    PREFIX "/"
    FILES
        resources/icons/logo.png
        resources/icons/shot.svg
        resources/icons/bid.svg
        resources/icons/heatmap.svg
        resources/fonts/SpaceGrotesk-Regular.ttf
        resources/fonts/SpaceGrotesk-Bold.ttf
        resources/fonts/JetBrainsMono-Regular.ttf
        resources/styles/dark_theme.qss
)

# ─── Platform-specific settings ───────────────────────────────────────────────
if(WIN32)
    set(APP_ICON_RC resources/icons/app_icon.rc)
    set(PLATFORM_SOURCES ${APP_ICON_RC})
elseif(APPLE)
    set(MACOSX_BUNDLE_ICON_FILE logo.icns)
    set(APP_ICON_MACOS resources/icons/logo.icns)
    set_source_files_properties(${APP_ICON_MACOS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set(PLATFORM_SOURCES ${APP_ICON_MACOS})
endif()

# ─── Sources ──────────────────────────────────────────────────────────────────
set(FRONTEND_SOURCES
    main.cpp
    mainwindow.h
    mainwindow.cpp
    # ── Widgets ──
    widgets/shot_table_widget.h
    widgets/shot_table_widget.cpp
    widgets/bid_panel_widget.h
    widgets/bid_panel_widget.cpp
    widgets/artist_table_widget.h
    widgets/artist_table_widget.cpp
    widgets/heatmap_widget.h
    widgets/heatmap_widget.cpp
    widgets/stats_bar_widget.h
    widgets/stats_bar_widget.cpp
    widgets/notification_panel.h
    widgets/notification_panel.cpp
    widgets/review_widget.h
    widgets/review_widget.cpp
    widgets/onboarding_widget.h
    widgets/onboarding_widget.cpp
    # ── Dialogs ──
    dialogs/add_shot_dialog.h
    dialogs/add_shot_dialog.cpp
    dialogs/add_artist_dialog.h
    dialogs/add_artist_dialog.cpp
    dialogs/license_dialog.h
    dialogs/license_dialog.cpp
    dialogs/settings_dialog.h
    dialogs/settings_dialog.cpp
    dialogs/project_dialog.h
    dialogs/project_dialog.cpp
    # ── Models (Qt item models for views) ──
    models/shot_table_model.h
    models/shot_table_model.cpp
    models/artist_table_model.h
    models/artist_table_model.cpp
    # ── Style ──
    style/theme_manager.h
    style/theme_manager.cpp
    style/glassmorphism_style.h
    style/glassmorphism_style.cpp
    # ── Controllers ──
    controllers/shot_controller.h
    controllers/shot_controller.cpp
    controllers/bid_controller.h
    controllers/bid_controller.cpp
    ${PLATFORM_SOURCES}
)

# ─── Executable ───────────────────────────────────────────────────────────────
if(APPLE)
    add_executable(BBStudioOS MACOSX_BUNDLE ${FRONTEND_SOURCES} ${BB_RESOURCES})
    set_target_properties(BBStudioOS PROPERTIES
        MACOSX_BUNDLE_BUNDLE_NAME       "BLACKBOY Studio OS"
        MACOSX_BUNDLE_BUNDLE_VERSION    "1.0.0"
        MACOSX_BUNDLE_GUI_IDENTIFIER    "com.blackboy.studio-os"
        MACOSX_BUNDLE_ICON_FILE         "logo.icns"
    )
elseif(WIN32)
    add_executable(BBStudioOS WIN32 ${FRONTEND_SOURCES} ${BB_RESOURCES})
elseif(ANDROID)
    add_library(BBStudioOS SHARED ${FRONTEND_SOURCES} ${BB_RESOURCES})
else()
    add_executable(BBStudioOS ${FRONTEND_SOURCES} ${BB_RESOURCES})
endif()

target_include_directories(BBStudioOS PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../shared
)

target_link_libraries(BBStudioOS PRIVATE
    bb_shared
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::WebSockets
    Qt6::Sql
    Qt6::Concurrent
    Qt6::Charts
    Qt6::Multimedia
    Qt6::MultimediaWidgets
    Qt6::Svg
)

set_target_properties(BBStudioOS PROPERTIES
    CXX_STANDARD 17
    OUTPUT_NAME  "BBStudioOS"
)

# ─── Android-specific ─────────────────────────────────────────────────────────
if(ANDROID)
    include(${CMAKE_ANDROID_NDK}/build/cmake/android.toolchain.cmake OPTIONAL)
    set_property(TARGET BBStudioOS PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/android")
    set_property(TARGET BBStudioOS PROPERTY QT_ANDROID_VERSION_NAME "1.0.0")
    set_property(TARGET BBStudioOS PROPERTY QT_ANDROID_VERSION_CODE 1)
endif()

# ─── Install ──────────────────────────────────────────────────────────────────
install(TARGETS BBStudioOS
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# macOS: package with macdeployqt → .dmg
if(APPLE)
    find_program(MACDEPLOYQT macdeployqt HINTS ${Qt6_DIR}/../../../bin)
    add_custom_command(TARGET BBStudioOS POST_BUILD
        COMMAND ${MACDEPLOYQT} "$<TARGET_BUNDLE_DIR:BBStudioOS>"
                -dmg -no-strip
        COMMENT "Running macdeployqt...")
endif()

# Windows: package with windeployqt → CPack → .msi
if(WIN32)
    find_program(WINDEPLOYQT windeployqt HINTS ${Qt6_DIR}/../../../bin)
    add_custom_command(TARGET BBStudioOS POST_BUILD
        COMMAND ${WINDEPLOYQT} "$<TARGET_FILE:BBStudioOS>"
        COMMENT "Running windeployqt...")

    set(CPACK_GENERATOR "WIX")
    set(CPACK_PACKAGE_NAME "BLACKBOY Studio OS")
    set(CPACK_PACKAGE_VERSION "1.0.0")
    set(CPACK_PACKAGE_VENDOR "BLACKBOY Studios")
    set(CPACK_WIX_UPGRADE_GUID "E1A2B3C4-D5E6-F7A8-B9C0-D1E2F3A4B5C6")
    include(CPack)
endif()
