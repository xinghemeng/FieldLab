#include <gtest/gtest.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <sys/wait.h>
#include <unistd.h>

namespace {
constexpr char kFieldlabCliPath[] = FIELDLAB_CLI_PATH;

struct CommandResult {
    int exit_code;
    std::string stdout_text;
    std::string stderr_text;
};

void ThrowSystemError(const char* operation){
    const int error_code = errno;
    throw std::runtime_error(std::string(operation) + ": " +
        std::strerror(error_code));
}

class TemporaryFile final {
private:
    int descriptor_;
    std::string path_;
public:
    TemporaryFile() {
        char pattern[] = "/tmp/fieldlab-cli-test-XXXXXX";
        descriptor_ = mkstemp(pattern);
        if (descriptor_ == -1) {
            ThrowSystemError("mkstemp");
        }
        path_ = pattern;
    }

    ~TemporaryFile() {
        Close();
        if (!path_.empty()){
            unlink(path_.c_str());
        }
    }

    TemporaryFile(const TemporaryFile&) = delete;
    TemporaryFile& operator=(const TemporaryFile&) = delete;

    int GetDescriptor() const noexcept {
        return descriptor_;
    }

    void Close() noexcept {
        if (descriptor_ >= 0) {
            close(descriptor_);
            descriptor_ = -1;
        }
    }

    std::string ReadContents() const{
        std::ifstream input(path_, std::ios::binary);
        if (!input) {
            throw std::runtime_error("Failed to read temporary output file");
        }
        return std::string(std::istreambuf_iterator<char>(input), 
                    std::istreambuf_iterator<char>());
    }
};

CommandResult RunCli(const std::vector<std::string>& arguments) {
    TemporaryFile stdout_file;
    TemporaryFile stderr_file;

    std::vector<char*> argv;
    argv.reserve(arguments.size() + 2);
    argv.push_back(const_cast<char*>(kFieldlabCliPath));

    for (const std::string& argument : arguments) {
        argv.push_back(const_cast<char*>(argument.c_str()));
    }
    argv.push_back(nullptr);

    const pid_t process_id = fork();
    if (process_id == -1) {
        ThrowSystemError("fork");
    }

    if (process_id == 0) {
        if (dup2(stdout_file.GetDescriptor(), STDOUT_FILENO) == -1) {
            std::perror("dup2 stdout");
            _exit(127);
        }
        if (dup2(stderr_file.GetDescriptor(), STDERR_FILENO) == -1) {
            std::perror("dup2 stderr");
            _exit(127);
        }

        close(stdout_file.GetDescriptor ());
        close(stderr_file.GetDescriptor());

        execv(kFieldlabCliPath, argv.data());
        std::perror("execv");
        _exit(127);
    }

    stdout_file.Close();
    stderr_file.Close();

    int process_status = 0;
    while (waitpid(process_id, &process_status, 0) == -1) {
        if (errno != EINTR) {
            ThrowSystemError("waitpid");
        }
    }

    CommandResult result{0, stdout_file.ReadContents(), stderr_file.ReadContents()};

    if (WIFEXITED(process_status)) {
        result.exit_code = WEXITSTATUS(process_status);
        return result;
    } 
    if (WIFSIGNALED(process_status)) {
        result.exit_code = 128 + WTERMSIG(process_status);
        return result;
    } 
    throw std::runtime_error("CLI process terminated unexpectedly");
}

TEST(FieldlabCli, HelpWritesToStdoutAndSucceeds) {
    CommandResult result = RunCli({"--help"});
    EXPECT_EQ(result.exit_code, 0);
    EXPECT_NE(result.stdout_text.find("FieldLab"), std::string::npos);
    EXPECT_NE(result.stdout_text.find("--version"), std::string::npos);
    EXPECT_TRUE(result.stderr_text.empty());
}

TEST(FieldlabCli, VersionWritesMetadataToStdoutAndSucceeds) {
  const CommandResult result = RunCli({"--version"});

  EXPECT_EQ(result.exit_code, 0);
  EXPECT_NE(result.stdout_text.find("FieldLab 0.1.0"), std::string::npos);
  EXPECT_NE(result.stdout_text.find("Build:"), std::string::npos);
  EXPECT_NE(result.stdout_text.find("Result contract: 1.0"),
            std::string::npos);
  EXPECT_TRUE(result.stderr_text.empty());
}

TEST(FieldlabCli, InvalidOptionWritesToStderrAndReturnsUsageError) {
  const CommandResult result = RunCli({"--not-a-real-option"});

  EXPECT_EQ(result.exit_code, 2);
  EXPECT_TRUE(result.stdout_text.empty());
  EXPECT_NE(result.stderr_text.find("--not-a-real-option"),
            std::string::npos);
}

} // namespace 