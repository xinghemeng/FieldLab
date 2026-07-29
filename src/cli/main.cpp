#include <CLI/CLI.hpp>

int main(int argc, char** argv){
    CLI::App app{"FieldLab point-cloud processing CLI"};
    app.set_help_flag("-h,--help", "print this help message and exit.");
    app.set_version_flag(
        "--version", 
        "FieldLab " FIELDLAB_VERSION "\n"
        "Build: " FIELDLAB_BUILD_TYPE "\n"
        "Result contract: " FIELDLAB_RESULT_CONTRACT_VERSION);
    try{
        app.parse(argc, argv);
    } catch (const CLI::ParseError &error) {
        return app.exit(error);
    }
}
