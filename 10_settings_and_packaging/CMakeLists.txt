cmake_minimum_required(VERSION 3.25)
project(settings_and_packaging VERSION 1.0.0 LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)
include(GNUInstallDirs)

enable_testing()

add_tutorial_example(settings_and_packaging main.cpp settings.hpp)
set_target_properties(settings_and_packaging PROPERTIES OUTPUT_NAME greeter)

# Saving and loading do not need a window, so they have their own test.
add_tutorial_test(settings_test settings_test.cpp)

# === Installing ===
# The program, the desktop file and the icon go to the usual places.
set(app_id org.example.gtktutorial.greeter)
install(TARGETS settings_and_packaging RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${app_id}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES ${app_id}.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

# === Packaging ===
# "cpack -G DEB" in the build folder makes the .deb file. This is only set up
# when the folder is built on its own, because a package describes one program.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CPACK_GENERATOR DEB)
    set(CPACK_PACKAGE_NAME gtktutorial-greeter)
    set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Small GTK 4 example that saves its settings")
    set(CPACK_PACKAGE_CONTACT "GtkTutorialCpp contributors <noreply@example.org>")
    set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
    set(CPACK_DEBIAN_PACKAGE_SECTION utils)
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON) # finds the needed libraries automatically
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    include(CPack)
endif()
