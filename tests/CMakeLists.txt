add_custom_target(fieldlab_tests)
add_executable(fieldlab_cli_version_help_test
    cli/version_help_test.cpp
)

target_link_libraries(fieldlab_cli_version_help_test
    PRIVATE
        GTest::gtest_main
)

target_compile_definitions(fieldlab_cli_version_help_test PRIVATE
    "FIELDLAB_CLI_PATH=\"$<TARGET_FILE:fieldlab_cli>\""
)

add_dependencies(fieldlab_cli_version_help_test fieldlab_cli)

add_test(
    NAME fieldlab_cli.version_help
    COMMAND fieldlab_cli_version_help_test
)

fieldlab_enable_warnings(fieldlab_cli_version_help_test)
fieldlab_enable_sanitizers(fieldlab_cli_version_help_test)