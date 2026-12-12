cmake_minimum_required(VERSION 3.24)
project(Finanzas VERSION 1.2.0 DESCRIPTION "Finanzas personales: cuánto puedo gastar este mes" LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# LTO en Release: el compilador optimiza a través de todos los archivos.
include(CheckIPOSupported)
check_ipo_supported(RESULT HAS_LTO OUTPUT _ipo_msg)
if(HAS_LTO)
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
endif()

# ---------------- SQLite embebido (amalgamation, sin dependencias) ----------------
add_library(sqlite3 STATIC third_party/sqlite/sqlite3.c)
target_include_directories(sqlite3 PUBLIC third_party/sqlite)
target_compile_options(sqlite3 PRIVATE $<$<C_COMPILER_ID:GNU>:-Wno-stringop-overread>)
target_compile_definitions(sqlite3 PRIVATE
  SQLITE_DQS=0 SQLITE_THREADSAFE=0 SQLITE_DEFAULT_MEMSTATUS=0 SQLITE_DEFAULT_WAL_SYNCHRONOUS=1
  SQLITE_LIKE_DOESNT_MATCH_BLOBS SQLITE_OMIT_DEPRECATED SQLITE_OMIT_LOAD_EXTENSION
  SQLITE_OMIT_SHARED_CACHE SQLITE_USE_ALLOCA SQLITE_MAX_EXPR_DEPTH=0)
set_target_properties(sqlite3 PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ---------------- Núcleo (C++ puro, sin Qt) ----------------
add_library(fincore STATIC src/core/store.cpp src/core/engine.cpp src/core/text.cpp src/core/quick.cpp src/core/loans.cpp)
target_include_directories(fincore PUBLIC src)
target_link_libraries(fincore PUBLIC sqlite3)
if(MSVC)
  target_compile_options(fincore PRIVATE /W4 /utf-8)
else()
  target_compile_options(fincore PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------- Pruebas ----------------
option(FINANZAS_TESTS "Compilar pruebas del núcleo" ON)
if(FINANZAS_TESTS)
  enable_testing()
  add_executable(core_test tests/core_test.cpp)
  target_link_libraries(core_test PRIVATE fincore)
  add_test(NAME core COMMAND core_test)
endif()

# ---------------- App Qt Quick ----------------
find_package(Qt6 6.8 REQUIRED COMPONENTS Gui Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.8)
qt_policy(SET QTP0004 NEW)

qt_add_executable(finanzas WIN32 MACOSX_BUNDLE src/app/main.cpp src/app/devtools.cpp)
set_target_properties(finanzas PROPERTIES OUTPUT_NAME "finanzas")

set(QML_FILES
  qml/Main.qml
  qml/theme/Theme.qml qml/theme/Hotkeys.qml
  qml/controls/Btn.qml qml/controls/Field.qml qml/controls/Combo.qml qml/controls/Segmented.qml
  qml/controls/DateField.qml qml/controls/MonthStepper.qml qml/controls/MonthBar.qml qml/controls/Toggle.qml
  qml/layout/Surface.qml qml/layout/ScrollPage.qml qml/layout/SmoothWheel.qml qml/layout/Scroll.qml
  qml/layout/Sheet.qml qml/layout/PageHeader.qml qml/layout/Tile.qml
  qml/display/Icon.qml qml/display/Money.qml qml/display/Bar.qml qml/display/Heading.qml
  qml/display/Label.qml qml/display/Row2.qml qml/display/Toast.qml qml/display/KeyCap.qml qml/display/BigMoney.qml qml/display/ToolTipText.qml
  qml/pages/Dashboard.qml qml/pages/Movements.qml qml/pages/Accounts.qml qml/pages/Planner.qml qml/pages/Loans.qml qml/pages/SettingsPage.qml
  qml/dialogs/TxnDialog.qml qml/dialogs/AccountDialog.qml qml/dialogs/RecurringDialog.qml qml/dialogs/PlannedDialog.qml
  qml/dialogs/QuickDialog.qml qml/dialogs/LoanDialog.qml qml/dialogs/ShortcutsDialog.qml
)
set_source_files_properties(qml/theme/Theme.qml qml/theme/Hotkeys.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(finanzas
  URI Finanzas
  VERSION 1.0
  QML_FILES ${QML_FILES}
  SOURCES
    src/app/format.hpp src/app/format.cpp
    src/app/txnmodel.hpp src/app/txnmodel.cpp
    src/app/backend.hpp src/app/backend.cpp src/app/backend_views.cpp src/app/backend_actions.cpp
  RESOURCES assets/fonts/Geist.ttf assets/fonts/GeistMono.ttf assets/icon.svg
)

target_include_directories(finanzas PRIVATE src/app)
target_link_libraries(finanzas PRIVATE fincore Qt6::Gui Qt6::Quick Qt6::QuickControls2)
target_compile_definitions(finanzas PRIVATE FINANZAS_VERSION="${PROJECT_VERSION}"
  $<$<CONFIG:Release>:QT_NO_DEBUG_OUTPUT QT_NO_INFO_OUTPUT>)
if(WIN32)
  target_sources(finanzas PRIVATE packaging/windows/finanzas.rc)
endif()

# ---------------- Instalación ----------------
include(GNUInstallDirs)
install(TARGETS finanzas BUNDLE DESTINATION . RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(UNIX AND NOT APPLE)
  install(FILES packaging/linux/finanzas.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES assets/icon.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps RENAME finanzas.svg)
  install(FILES packaging/linux/finanzas-256.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps RENAME finanzas.png)
endif()

if(WIN32)
  # Copia las DLL de Qt y los módulos QML junto al .exe al instalar (windeployqt).
  qt_generate_deploy_qml_app_script(TARGET finanzas OUTPUT_SCRIPT _deploy NO_TRANSLATIONS)
  install(SCRIPT ${_deploy})
endif()

# ---------------- Paquetes (cpack) ----------------
set(CPACK_PACKAGE_NAME "finanzas")
set(CPACK_PACKAGE_VENDOR "Finanzas")
set(CPACK_PACKAGE_CONTACT "https://github.com/YoEl-Zomb01d3/finance-app/issues")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "Finanzas")
set(CPACK_PACKAGE_EXECUTABLES "finanzas;Finanzas")
set(CPACK_STRIP_FILES ON)
if(WIN32)
  set(CPACK_GENERATOR "NSIS;ZIP")
  set(CPACK_PACKAGE_FILE_NAME "Finanzas-${PROJECT_VERSION}-win64")
  set(CPACK_NSIS_DISPLAY_NAME "Finanzas")
  set(CPACK_NSIS_MUI_ICON "${CMAKE_SOURCE_DIR}/packaging/windows/finanzas.ico")
  set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\\\finanzas.exe")
  set(CPACK_NSIS_CREATE_ICONS_EXTRA "CreateShortCut '$DESKTOP\\\\Finanzas.lnk' '$INSTDIR\\\\bin\\\\finanzas.exe'")
  set(CPACK_NSIS_DELETE_ICONS_EXTRA "Delete '$DESKTOP\\\\Finanzas.lnk'")
  set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
else()
  # RPM para Fedora. Para cualquier otra distro: AppImage (packaging/linux/appimage.sh).
  set(CPACK_GENERATOR "RPM")
  set(CPACK_RPM_PACKAGE_LICENSE "MIT")
  set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
  set(CPACK_RPM_PACKAGE_URL "https://github.com/YoEl-Zomb01d3/finance-app")
  set(CPACK_RPM_PACKAGE_REQUIRES "qt6-qtbase-gui >= 6.8, qt6-qtdeclarative >= 6.8")
  set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION /usr/share/applications /usr/share/icons
      /usr/share/icons/hicolor /usr/share/icons/hicolor/scalable /usr/share/icons/hicolor/scalable/apps
      /usr/share/icons/hicolor/256x256 /usr/share/icons/hicolor/256x256/apps)
endif()
include(CPack)
