add_library(services.nimble_attribute_storage ${EMIL_EXCLUDE_FROM_ALL} STATIC)

target_link_libraries(services.nimble_attribute_storage PUBLIC
    infra.util
    services.ble
)

target_sources(services.nimble_attribute_storage PRIVATE
    AttributeStorage.cpp
    AttributeStorage.hpp
)

add_subdirectory(test)
