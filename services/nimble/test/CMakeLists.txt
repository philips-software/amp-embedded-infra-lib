add_executable(services.nimble_test)
emil_build_for(services.nimble_test BOOL EMIL_BUILD_TESTS)
emil_add_test(services.nimble_test)

target_link_libraries(services.nimble_test PUBLIC
    gmock_main
    services.nimble_attribute_storage
)

target_sources(services.nimble_test PRIVATE
    TestAttributeStorage.cpp
)
