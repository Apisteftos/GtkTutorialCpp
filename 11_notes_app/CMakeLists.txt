cmake_minimum_required(VERSION 3.25)
project(notes_app VERSION 1.0.0 LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)
include(GNUInstallDirs)

enable_testing()

add_tutorial_example(notes_app
    main.cpp
    note_window.cpp
    note_window.hpp
    note_store.hpp
    settings.hpp)
set_target_properties(notes_app PROPERTIES OUTPUT_NAME notes)

# Storing, searching and saving notes do not need a window, so they have a test.
add_tutorial_test(notes_test notes_test.cpp)

# === Installing ===
set(app_id org.example.gtktutorial.notes)
install(TARGETS notes_app RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${app_id}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES ${app_id}.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

# === Packaging ===
# Only when this folder is built on its own: "cpack -G DEB" in the build folder.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CPACK_GENERATOR DEB)
    set(CPACK_PACKAGE_NAME gtktutorial-notes)
    set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Small GTK 4 notes application")
    set(CPACK_PACKAGE_CONTACT "GtkTutorialCpp contributors <noreply@example.org>")
    set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
    set(CPACK_DEBIAN_PACKAGE_SECTION utils)
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    include(CPack)
endif()
