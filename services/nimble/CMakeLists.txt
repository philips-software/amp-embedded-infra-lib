add_library(services.nimble_attribute_storage ${EMIL_EXCLUDE_FROM_ALL} STATIC)

target_link_libraries(services.nimble_attribute_storage PUBLIC
    infra.util
    services.ble
)

target_sources(services.nimble_attribute_storage PRIVATE
    AttributeStorage.cpp
    AttributeStorage.hpp
)

if (NOT EMIL_EXTERNAL_NIMBLE_TARGET STREQUAL "")
    add_library(services.nimble ${EMIL_EXCLUDE_FROM_ALL} STATIC)

    target_link_libraries(services.nimble PUBLIC
        ${EMIL_EXTERNAL_NIMBLE_TARGET}
        hal.interfaces
        infra.event
        infra.util
        services.ble
        services.nimble_attribute_storage
        services.tracer
    )

    target_sources(services.nimble PRIVATE
        AuthoritativeBondStorageNimble.cpp
        AuthoritativeBondStorageNimble.hpp
        GapCentralNimble.cpp
        GapCentralNimble.hpp
        GapDeviceNameReader.cpp
        GapDeviceNameReader.hpp
        GapEventObserver.hpp
        GapNimble.cpp
        GapNimble.hpp
        GapNimbleUtilities.cpp
        GapNimbleUtilities.hpp
        GapPeripheralNimble.cpp
        GapPeripheralNimble.hpp
        GattClientNimble.cpp
        GattClientNimble.hpp
        GattServerNimble.cpp
        GattServerNimble.hpp
        LockGuard.hpp
        TracingGapCentralNimble.cpp
        TracingGapCentralNimble.hpp
        TracingGapNimble.cpp
        TracingGapNimble.hpp
        TracingGapPeripheralNimble.cpp
        TracingGapPeripheralNimble.hpp
        TracingGattClientNimble.cpp
        TracingGattClientNimble.hpp
        TracingGattServerNimble.cpp
        TracingGattServerNimble.hpp
    )
endif()

add_subdirectory(test)
