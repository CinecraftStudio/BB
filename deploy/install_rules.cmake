# =============================================================================
# BLACKBOY Studio OS — Install / Deploy Rules
# File: deploy/install_rules.cmake
# =============================================================================

include(GNUInstallDirs)

# ── Windows MSI via WiX CPack ─────────────────────────────────────────────────
if(WIN32)
    set(CPACK_GENERATOR "WIX;ZIP")
    set(CPACK_PACKAGE_NAME            "BLACKBOY Studio OS")
    set(CPACK_PACKAGE_VENDOR          "BLACKBOY Studios")
    set(CPACK_PACKAGE_VERSION         "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "VFX Pipeline + Financial Intelligence System")
    set(CPACK_WIX_UPGRADE_GUID        "E1A2B3C4-D5E6-F7A8-B9C0-D1E2F3A4B5C6")
    set(CPACK_WIX_PRODUCT_ICON        "${CMAKE_SOURCE_DIR}/src/frontend/resources/icons/logo.ico")
    set(CPACK_WIX_UI_BANNER           "${CMAKE_SOURCE_DIR}/deploy/wix_banner.bmp")
    set(CPACK_WIX_PROGRAM_MENU_FOLDER "BLACKBOY Studios")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "BLACKBOY Studio OS")
    set(CPACK_RESOURCE_FILE_LICENSE   "${CMAKE_SOURCE_DIR}/docs/LICENSE.txt")
    install(TARGETS BBStudioOS BBStudioServer
        RUNTIME DESTINATION bin)
    # Deploy Qt DLLs (windeployqt runs POST_BUILD in frontend/CMakeLists.txt)
    install(DIRECTORY "${CMAKE_BINARY_DIR}/bin/"
        DESTINATION bin
        FILES_MATCHING PATTERN "*.dll")
    include(CPack)
endif()

# ── macOS DMG via macdeployqt ─────────────────────────────────────────────────
if(APPLE)
    set(CPACK_GENERATOR "DragNDrop")
    set(CPACK_DMG_VOLUME_NAME "BLACKBOY Studio OS")
    set(CPACK_DMG_BACKGROUND_IMAGE "${CMAKE_SOURCE_DIR}/deploy/dmg_background.png")
    set(CPACK_PACKAGE_FILE_NAME "BBStudioOS-${PROJECT_VERSION}-macOS")
    install(TARGETS BBStudioOS
        BUNDLE DESTINATION .)
    install(TARGETS BBStudioServer
        RUNTIME DESTINATION BBStudioOS.app/Contents/MacOS)
    include(CPack)
endif()

# ── Linux AppImage / DEB ──────────────────────────────────────────────────────
if(UNIX AND NOT APPLE AND NOT ANDROID)
    set(CPACK_GENERATOR "DEB;TGZ")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "BLACKBOY Studios <build@blackboy.studio>")
    set(CPACK_DEBIAN_PACKAGE_DEPENDS    "libqt6core6, libqt6gui6, libqt6widgets6, libqt6network6, libqt6sql6")
    set(CPACK_DEBIAN_PACKAGE_SECTION    "graphics")
    set(CPACK_PACKAGE_FILE_NAME         "bbstudioos_${PROJECT_VERSION}_amd64")
    install(TARGETS BBStudioOS BBStudioServer
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES "${CMAKE_SOURCE_DIR}/deploy/bbstudioos.desktop"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
    install(FILES "${CMAKE_SOURCE_DIR}/src/frontend/resources/icons/logo.png"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps"
        RENAME bbstudioos.png)

    # AppImage helper script
    install(FILES "${CMAKE_SOURCE_DIR}/deploy/build_appimage.sh"
        DESTINATION "${CMAKE_INSTALL_BINDIR}"
        PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
    include(CPack)
endif()
