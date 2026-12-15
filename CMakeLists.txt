cmake_minimum_required(VERSION 3.21)

project(ModernNotes VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Sql)
find_package(ICU QUIET COMPONENTS uc i18n)

qt_standard_project_setup()

# ---------------------------------------------------------------------------
# Core library: storage, domain models, services (no UI dependencies)
# ---------------------------------------------------------------------------
set(CORE_SOURCES
    src/models/Note.h
    src/models/Folder.h
    src/models/NoteListModel.h
    src/models/NoteListModel.cpp
    src/models/FolderListModel.h
    src/models/FolderListModel.cpp

    src/database/DatabaseManager.h
    src/database/DatabaseManager.cpp
    src/database/NoteRepository.h
    src/database/NoteRepository.cpp
    src/database/FolderRepository.h
    src/database/FolderRepository.cpp

    src/services/SettingsService.h
    src/services/SettingsService.cpp
    src/services/ExportService.h
    src/services/ExportService.cpp
    src/services/ImportService.h
    src/services/ImportService.cpp
    src/services/BackupService.h
    src/services/BackupService.cpp
    src/services/RichTextFormatter.h
    src/services/RichTextFormatter.cpp

    src/localization/CalendarFormatter.h
    src/localization/CalendarFormatter.cpp
    src/localization/LocalizationManager.h
    src/localization/LocalizationManager.cpp

    src/utils/PersianDate.h
    src/utils/PersianDate.cpp
    src/utils/TextUtils.h
    src/utils/TextUtils.cpp
)

add_library(modernnotes_core STATIC ${CORE_SOURCES})
target_include_directories(modernnotes_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(modernnotes_core PUBLIC Qt6::Core Qt6::Gui Qt6::Sql)
target_compile_definitions(modernnotes_core PUBLIC QT_NO_CAST_FROM_ASCII)

if(ICU_FOUND)
    target_link_libraries(modernnotes_core PUBLIC ICU::uc ICU::i18n)
else()
    # MSYS2's ICU does not ship a CMake config, but the import libraries are
    # on the standard MinGW search path. Detect them explicitly so a missing
    # ICU stops the configure step instead of failing later at link time.
    find_path(ICU_INCLUDE_DIR unicode/udat.h)
    find_library(ICUUC_LIBRARY NAMES icuuc)
    find_library(ICUI18N_LIBRARY NAMES icui18n)
    if(NOT ICU_INCLUDE_DIR OR NOT ICUUC_LIBRARY OR NOT ICUI18N_LIBRARY)
        message(FATAL_ERROR
            "ICU (uc and i18n) is required for calendar formatting but was not found. "
            "Install ICU, add its prefix to CMAKE_PREFIX_PATH, or make sure the ICU "
            "import libraries are on the compiler search path.")
    endif()
    target_include_directories(modernnotes_core PUBLIC ${ICU_INCLUDE_DIR})
    target_link_libraries(modernnotes_core PUBLIC ${ICUUC_LIBRARY} ${ICUI18N_LIBRARY})
endif()

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------
set(APP_SOURCES
    src/main.cpp
    src/controllers/ApplicationController.h
    src/controllers/ApplicationController.cpp
    src/controllers/NoteEditorController.h
    src/controllers/NoteEditorController.cpp
)

qt_add_executable(ModernNotes ${APP_SOURCES})
target_link_libraries(ModernNotes PRIVATE
    modernnotes_core
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Qml
)

file(GLOB_RECURSE APP_QML_FILES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/qml/*.qml
    ${CMAKE_CURRENT_SOURCE_DIR}/qml/*.js
)
file(GLOB APP_FONT_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/resources/fonts/*.ttf)
file(GLOB APP_ICON_FILES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/*.png
)
file(GLOB APP_I18N_FILES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/i18n/*.qm
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/i18n/*.json
)

qt_add_resources(ModernNotes "app_assets"
    PREFIX "/"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        ${APP_QML_FILES}
        ${APP_FONT_FILES}
        ${APP_ICON_FILES}
        ${APP_I18N_FILES}
)

# A GUI application should not open a console window on Windows.
if(WIN32)
    set_target_properties(ModernNotes PROPERTIES WIN32_EXECUTABLE TRUE)
    # Embed the multi-size icon and version information in the executable.
    target_sources(ModernNotes PRIVATE resources/win/modernnotes.rc)
endif()

include(GNUInstallDirs)
install(TARGETS ModernNotes RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES README.md LICENSE THIRD_PARTY_NOTICES.md
        DESTINATION ${CMAKE_INSTALL_DOCDIR})

# Desktop integration assets for Linux. They are installed by CMake, but the
# Linux build itself is not verified on this Windows development machine.
if(UNIX AND NOT APPLE)
    install(FILES resources/linux/modernnotes.desktop
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    foreach(icon_size 48 64 128 256 512)
        install(FILES
                resources/linux/icons/hicolor/${icon_size}x${icon_size}/apps/modernnotes.png
                DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${icon_size}x${icon_size}/apps)
    endforeach()
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
option(MODERNNOTES_BUILD_TESTS "Build the automated test suite" ON)
if(MODERNNOTES_BUILD_TESTS)
    find_package(Qt6 QUIET COMPONENTS Test)
    if(Qt6Test_FOUND)
        enable_testing()
        add_subdirectory(tests)
    endif()
endif()

# ---------------------------------------------------------------------------
# CPack: Debian and RPM packages for Linux (generated by CI, not locally)
# ---------------------------------------------------------------------------
set(CPACK_PACKAGE_NAME "modernnotes")
set(CPACK_PACKAGE_VENDOR "ModernNotes contributors")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
    "Local-first desktop notes with rich text and calendar-aware localization")
set(CPACK_PACKAGE_CONTACT "ModernNotes contributors")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_CHECKSUM "SHA256")
set(CPACK_STRIP_FILES TRUE)
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
if(UNIX AND NOT APPLE)
    set(CPACK_GENERATOR "DEB;RPM")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "ModernNotes contributors")
    set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
    set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_FILE_NAME "DEB-DEFAULT")
    # The QML imports and the SQLite driver are loaded at runtime, so neither
    # dpkg-shlibdeps nor rpm's autoreqprov can discover them. Declare them
    # explicitly; the linked Qt libraries are still added automatically.
    #
    # The application imports QtCore, QtQml, QtQuick, QtQuick.Controls,
    # QtQuick.Dialogs, QtQuick.Layouts and QtQuick.Shapes. Controls pulls the
    # Templates/Window/Shapes modules transitively, but every module the QML
    # engine loads directly is listed here so a future dependency trim cannot
    # remove it silently.
    set(CPACK_DEBIAN_PACKAGE_DEPENDS
        "qml6-module-qtcore, qml6-module-qtqml, qml6-module-qtqml-models, qml6-module-qtqml-workerscript, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-dialogs, qml6-module-qtquick-layouts, qml6-module-qtquick-shapes, qml6-module-qtquick-templates, qml6-module-qtquick-window, qml6-module-qt-labs-folderlistmodel, libqt6sql6-sqlite, qt6-qpa-plugins")
    # The XCB platform plugin is required on X11. The Wayland plugin is
    # recommended so the package also works natively on Wayland desktops.
    set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "qt6-wayland")
    set(CPACK_RPM_PACKAGE_LICENSE "MIT")
    set(CPACK_RPM_PACKAGE_GROUP "Applications/Editors")
    set(CPACK_RPM_PACKAGE_AUTOREQPROV ON)
    # Fedora package names for the same runtime-only dependencies. Unlike
    # Debian, Fedora ships QtQuick.Controls, Dialogs, Layouts and Shapes as part
    # of qt6-qtdeclarative, and the SQLite driver inside qt6-qtbase; there are no
    # qt6-qtquickcontrols2 or qt6-qtbase-sqlite packages. The linked libraries
    # also add qt6-qtbase automatically, and qt6-qtbase-gui owns the platform
    # plugins, so both are declared explicitly.
    set(CPACK_RPM_PACKAGE_REQUIRES
        "qt6-qtbase >= 6.5, qt6-qtbase-gui >= 6.5, qt6-qtdeclarative >= 6.5")
    set(CPACK_RPM_PACKAGE_SUGGESTS "qt6-qtwayland")
    set(CPACK_RPM_FILE_NAME "RPM-DEFAULT")
endif()
include(CPack)
