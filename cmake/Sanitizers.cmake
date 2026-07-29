option(FIELDLAB_ENABLE_SANITIZERS
       "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

function(fieldlab_enable_sanitizers target)
    if(NOT FIELDLAB_ENABLE_SANITIZERS)
        return()
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(${target} PRIVATE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )
        target_link_options(${target} PRIVATE
            -fsanitize=address,undefined
        )
    else()
        message(FATAL_ERROR
            "FIELDLAB_ENABLE_SANITIZERS requires Clang or GCC")
    endif()
endfunction()