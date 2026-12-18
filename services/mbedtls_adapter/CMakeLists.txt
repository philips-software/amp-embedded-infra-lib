if (NOT EMIL_INCLUDE_MBEDTLS AND EMIL_EXTERNAL_MBEDTLS_TARGET STREQUAL "")
    return()
endif()

add_library(services.mbedtls_adapter ${EMIL_EXCLUDE_FROM_ALL} STATIC)

target_link_libraries(services.mbedtls_adapter PUBLIC
    hal.synchronous_interfaces
    infra.util
)

if (NOT EMIL_EXTERNAL_MBEDTLS_TARGET STREQUAL "")
    target_link_libraries(services.mbedtls_adapter PUBLIC
        ${EMIL_EXTERNAL_MBEDTLS_TARGET}
    )
else()
    target_link_libraries(services.mbedtls_adapter PUBLIC
        tfpsacrypto
    )
endif()

target_compile_definitions(services.mbedtls_adapter PRIVATE EMIL_MBEDTLS_CUSTOM_ENTROPY=$<BOOL:${EMIL_MBEDTLS_CUSTOM_ENTROPY}>)

target_sources(services.mbedtls_adapter PRIVATE
    MbedTlsAdapter.cpp
    MbedTlsAdapter.hpp
)
