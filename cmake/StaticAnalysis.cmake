option(FIELDLAB_ENABLE_CLANG_TIDY "Enable clang-tidy" OFF)
option(FIELDLAB_CLANG_TIDY_WARNINGS_AS_ERRORS
       "Treat clang-tidy diagnostics as errors" OFF)

if(FIELDLAB_ENABLE_CLANG_TIDY)
    find_program(FIELDLAB_CLANG_TIDY_EXECUTABLE
        NAMES clang-tidy
        REQUIRED
    )

    set(CMAKE_CXX_CLANG_TIDY
        "${FIELDLAB_CLANG_TIDY_EXECUTABLE}"
    )

    if(FIELDLAB_CLANG_TIDY_WARNINGS_AS_ERRORS)
        list(APPEND CMAKE_CXX_CLANG_TIDY "--warnings-as-errors=*")
    endif()
endif()