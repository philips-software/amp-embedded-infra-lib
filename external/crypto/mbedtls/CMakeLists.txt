# The release archive is used instead of the git tag, because it contains the
# TF-PSA-Crypto submodule and the generated sources (GEN_FILES requires Python packages).
FetchContent_Declare(
    mbedtls
    URL https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-4.1.2/mbedtls-4.1.2.tar.bz2
    URL_HASH SHA256=392215e5e4846df04e2f4c4516079303bd73edde837d8f3e68fb4d4d7ddf0126
)

set_directory_properties(PROPERTIES EXCLUDE_FROM_ALL On)

set(DISABLE_PACKAGE_CONFIG_AND_INSTALL On CACHE INTERNAL "")
set(ENABLE_TESTING Off CACHE INTERNAL "")
set(ENABLE_PROGRAMS Off CACHE INTERNAL "")
set(GEN_FILES Off CACHE INTERNAL "")
set(MBEDTLS_CONFIG_FILE "${CMAKE_CURRENT_LIST_DIR}/mbedtls_emil_config.h" CACHE INTERNAL "")
set(TF_PSA_CRYPTO_CONFIG_FILE "${CMAKE_CURRENT_LIST_DIR}/tf_psa_crypto_emil_config.h" CACHE INTERNAL "")

# mbedtls uses CMAKE_C_COMPILER_ID to determine the type of compiler used.
# When compiling with clang-cl, mbedtls thinks the clang compiler
# is used, and sets flags according to what clang expects as arguments.
# However, clang-cl expects MSVC like arguments. Therefore we have to trick mbedtls
# in to thinking MSVC is being used as a compiler.
# After making mbedtls available the original COMPILER_ID will be restored
set(ORIGINAL_C_COMPILER_ID ${CMAKE_C_COMPILER_ID})
set(ORIGINAL_CXX_COMPILER_ID ${CMAKE_CXX_COMPILER_ID})

if (CMAKE_C_SIMULATE_ID)
    set(CMAKE_C_COMPILER_ID ${CMAKE_C_SIMULATE_ID})
endif()

if (CMAKE_CXX_SIMULATE_ID)
    set(CMAKE_CXX_COMPILER_ID ${CMAKE_CXX_SIMULATE_ID})
endif()

FetchContent_MakeAvailable(mbedtls)

set(CMAKE_C_COMPILER_ID ${ORIGINAL_C_COMPILER_ID})
set(CMAKE_CXX_COMPILER_ID ${ORIGINAL_CXX_COMPILER_ID})

function(add_mbedtls_target_properties)
    foreach(target ${ARGN})
        # mbedtls is a C library whose targets are also consumed by C++ code.
        # The $<C_COMPILER_ID> / $<CXX_COMPILER_ID> generator expressions are
        # unreliable in this scope: just above, the compiler id is temporarily
        # spoofed to MSVC (CMAKE_C_SIMULATE_ID) so that mbedtls configures itself
        # for a clang-cl / MSVC-style command line. As a result the genex-based
        # branches never reach mbedtls' own C sources (e.g. x509_crt.c). To make
        # the warning suppressions actually land on the compile lines we select
        # the flags at configure time based on the (restored) detected compiler.
        set(_mbedtls_warning_suppressions)

        if(CMAKE_C_COMPILER_ID STREQUAL "Clang" OR CMAKE_C_COMPILER_ID STREQUAL "AppleClang")
            # see https://github.com/Mbed-TLS/mbedtls/pull/6966
            # mbedtls sets the -Wdocumentation flag, which throws warnings since clang-15
            list(APPEND _mbedtls_warning_suppressions -Wno-documentation -Wno-conversion)
        endif()

        if(CMAKE_C_COMPILER_ID STREQUAL "Clang")
            # -Wuninitialized-const-pointer / -Wunterminated-string-initialization
            # are treated as errors since clang-22
            if(CMAKE_C_COMPILER_VERSION VERSION_GREATER_EQUAL 22.0.0)
                list(APPEND _mbedtls_warning_suppressions -Wno-uninitialized-const-pointer -Wno-unterminated-string-initialization)
            endif()
        elseif(CMAKE_C_COMPILER_ID STREQUAL "AppleClang")
            if(CMAKE_C_COMPILER_VERSION VERSION_GREATER_EQUAL 21.0.0)
                list(APPEND _mbedtls_warning_suppressions -Wno-uninitialized-const-pointer -Wno-unterminated-string-initialization)
            endif()
        elseif(CMAKE_C_COMPILER_ID STREQUAL "GNU")
            # Warning treated as error when implicit conversion within mbedtls
            list(APPEND _mbedtls_warning_suppressions -Wno-conversion)
            # Warning treated as error since gcc-15
            if(CMAKE_C_COMPILER_VERSION VERSION_GREATER_EQUAL 15.0.0)
                list(APPEND _mbedtls_warning_suppressions -Wno-unterminated-string-initialization)
            endif()
        elseif(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
            list(APPEND _mbedtls_warning_suppressions /wd4244 /wd4267)
        endif()

        if(_mbedtls_warning_suppressions)
            target_compile_options(${target} PRIVATE ${_mbedtls_warning_suppressions})
        endif()

        target_include_directories(${target} PUBLIC
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/..>"
        )

        set_target_properties(${target} PROPERTIES FOLDER External/MbedTLS)
    endforeach()
endfunction()

function(collect_mbedtls_library_targets directory result)
    # Functions inherit the caller's variables; without resetting, each recursion level re-appends its parent's list
    set(libraryTargets "")
    get_property(targets DIRECTORY ${directory} PROPERTY BUILDSYSTEM_TARGETS)
    foreach(target ${targets})
        get_target_property(type ${target} TYPE)
        if (type MATCHES "^(STATIC|SHARED|OBJECT)_LIBRARY$")
            list(APPEND libraryTargets ${target})
        endif()
    endforeach()

    get_property(subdirectories DIRECTORY ${directory} PROPERTY SUBDIRECTORIES)
    foreach(subdirectory ${subdirectories})
        set(subdirectoryTargets "")
        collect_mbedtls_library_targets(${subdirectory} subdirectoryTargets)
        list(APPEND libraryTargets ${subdirectoryTargets})
    endforeach()

    set(${result} ${libraryTargets} PARENT_SCOPE)
endfunction()

# Most of the cryptography is built in object libraries; options must be applied to all of them
FetchContent_GetProperties(mbedtls SOURCE_DIR mbedtlsSourceDir)
collect_mbedtls_library_targets(${mbedtlsSourceDir} mbedtlsLibraryTargets)
set_property(GLOBAL PROPERTY EMIL_MBEDTLS_LIBRARY_TARGETS ${mbedtlsLibraryTargets})

add_mbedtls_target_properties(${mbedtlsLibraryTargets})

# The PSA random generator takes its entropy from mbedtls_platform_get_entropy, which services.mbedtls_adapter provides
if (EMIL_MBEDTLS_CUSTOM_ENTROPY AND NOT EMIL_HOST_BUILD)
    target_link_libraries(tfpsacrypto PUBLIC services.mbedtls_adapter)
endif()

foreach(target mbedtls-apidoc lib)
    if (TARGET ${target})
        set_target_properties(${target} PROPERTIES FOLDER External/MbedTLS)
    endif()
endforeach()

# Without optimization bignum_core fails to compile due to lack of assembly registers
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    foreach(target ${mbedtlsLibraryTargets})
        target_compile_options(${target} PRIVATE $<$<CONFIG:Debug,DebugOptimized>:-O2>)
    endforeach()
endif()
