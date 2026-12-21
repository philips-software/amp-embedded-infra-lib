#include "hal/synchronous_interfaces/test_doubles/SynchronousFlashStub.hpp"
#include "upgrade/boot_loader/VerifierHashOnly.hpp"
#include "gmock/gmock.h"
#include <array>
#include <numeric>

TEST(VerifierHashOnlyTest, incorrect_hash_size_is_invalid)
{
    hal::SynchronousFlashStub flash(1, 64);
    application::VerifierHashOnly verifier;
    EXPECT_EQ(false, verifier.IsValid(flash, { 0, 0 }, { 0, 4 }));
}

TEST(VerifierHashOnlyTest, incorrect_hash_is_invalid)
{
    hal::SynchronousFlashStub flash(1, 64);

    flash.sectors = {
        { 0, 1, 2, 3 }
    };

    flash.sectors[0].insert(flash.sectors[0].end(), 32, 0xFF);

    application::VerifierHashOnly verifier;
    EXPECT_EQ(false, verifier.IsValid(flash, { 4, 36 }, { 0, 4 }));
}

TEST(VerifierHashOnlyTest, correct_hash_as_signature_is_valid)
{
    hal::SynchronousFlashStub flash(1, 64);

    flash.sectors = {
        { 0, 1, 2, 3,
            0x05, 0x4E, 0xDE, 0xC1, 0xD0, 0x21, 0x1F, 0x62,
            0x4F, 0xED, 0x0C, 0xBC, 0xA9, 0xD4, 0xF9, 0x40,
            0x0B, 0x0E, 0x49, 0x1C, 0x43, 0x74, 0x2A, 0xF2,
            0xC5, 0xB0, 0xAB, 0xEB, 0xF0, 0xC9, 0x90, 0xD8 }
    };

    application::VerifierHashOnly verifier;
    EXPECT_EQ(true, verifier.IsValid(flash, { 4, 36 }, { 0, 4 }));
}

TEST(VerifierHashOnlyTest, empty_data_matches_sha256_fixture)
{
    hal::SynchronousFlashStub flash(1, 64);
    flash.sectors = {
        { 0xe3, 0xb0, 0xc4, 0x42, 0x98, 0xfc, 0x1c, 0x14,
            0x9a, 0xfb, 0xf4, 0xc8, 0x99, 0x6f, 0xb9, 0x24,
            0x27, 0xae, 0x41, 0xe4, 0x64, 0x9b, 0x93, 0x4c,
            0xa4, 0x95, 0x99, 0x1b, 0x78, 0x52, 0xb8, 0x55 }
    };
    application::VerifierHashOnly verifier;

    EXPECT_THAT(verifier.IsValid(flash, { 0, 32 }, { 32, 32 }), testing::IsTrue());
}

TEST(VerifierHashOnlyTest, data_crossing_flash_buffer_boundary_matches_sha256_fixture)
{
    hal::SynchronousFlashStub flash(1, 512);
    flash.sectors[0].resize(273);
    std::iota(flash.sectors[0].begin(), flash.sectors[0].begin() + 256, uint8_t{ 0 });
    std::iota(flash.sectors[0].begin() + 256, flash.sectors[0].end(), uint8_t{ 0 });
    const std::array<uint8_t, 32> expectedHash{
        0xca, 0x78, 0xff, 0xe1, 0xc3, 0x41, 0x19, 0x41,
        0x61, 0x18, 0x3d, 0x4e, 0xe3, 0x59, 0xa1, 0x3c,
        0x9c, 0xf0, 0xb4, 0x73, 0x6a, 0x88, 0x70, 0xc0,
        0xc0, 0x6f, 0x25, 0xf2, 0x69, 0x69, 0x9d, 0x74
    };
    flash.sectors[0].insert(flash.sectors[0].end(), expectedHash.begin(), expectedHash.end());
    application::VerifierHashOnly verifier;

    EXPECT_THAT(verifier.IsValid(flash, { 273, 305 }, { 0, 273 }), testing::IsTrue());
}
