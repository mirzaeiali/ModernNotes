cmake_minimum_required(VERSION 3.21)

set(TEST_SOURCES
    test_telenote.cpp
)

add_executable(telenote_tests ${TEST_SOURCES})
target_link_libraries(telenote_tests PRIVATE
    telenote_core
    Qt6::Test
    Qt6::Gui
    Qt6::Sql
)

# The translator and coverage data are embedded in the application; embed the
# same files in the test binary so localization can be exercised end to end.
qt_add_resources(telenote_tests "test_i18n"
    PREFIX "/"
    BASE "${CMAKE_SOURCE_DIR}"
    FILES ${APP_I18N_FILES}
)

add_test(NAME telenote_tests COMMAND telenote_tests)
set_tests_properties(telenote_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
