cmake_minimum_required(VERSION 3.21)

set(TEST_SOURCES
    test_modernnotes.cpp
)

add_executable(modernnotes_tests ${TEST_SOURCES})
target_link_libraries(modernnotes_tests PRIVATE
    modernnotes_core
    Qt6::Test
    Qt6::Gui
    Qt6::Sql
)

# The translator and coverage data are embedded in the application; embed the
# same files in the test binary so localization can be exercised end to end.
qt_add_resources(modernnotes_tests "test_i18n"
    PREFIX "/"
    BASE "${CMAKE_SOURCE_DIR}"
    FILES ${APP_I18N_FILES}
)

add_test(NAME modernnotes_tests COMMAND modernnotes_tests)
set_tests_properties(modernnotes_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
