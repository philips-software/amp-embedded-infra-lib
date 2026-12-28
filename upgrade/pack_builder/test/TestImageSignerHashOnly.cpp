#include "upgrade/pack_builder/ImageSignerHashOnly.hpp"
#include "gmock/gmock.h"

TEST(TestImageSignerHashOnly, should_report_algorithm_details)
{
    application::ImageSignerHashOnly signer;

    EXPECT_EQ(0, signer.SignatureMethod());
    EXPECT_EQ(32, signer.SignatureLength());
}

TEST(TestImageSignerHashOnly, should_hash_image)
{
    application::ImageSignerHashOnly signer;

    auto hash = signer.ImageSignature(std::vector<uint8_t>{ 0, 1, 2, 3 });
    EXPECT_EQ(32, hash.size());
    EXPECT_EQ((std::vector<uint8_t>{ 0x05, 0x4E, 0xDE, 0xC1, 0xD0, 0x21, 0x1F, 0x62,
                  0x4F, 0xED, 0x0C, 0xBC, 0xA9, 0xD4, 0xF9, 0x40,
                  0x0B, 0x0E, 0x49, 0x1C, 0x43, 0x74, 0x2A, 0xF2,
                  0xC5, 0xB0, 0xAB, 0xEB, 0xF0, 0xC9, 0x90, 0xD8 }),
        hash);
}

TEST(TestImageSignerHashOnly, should_check_signature)
{
    application::ImageSignerHashOnly signer;
    auto image = std::vector<uint8_t>{ 0, 1, 2, 3 };
    auto hash = signer.ImageSignature(image);

    EXPECT_TRUE(signer.CheckSignature(hash, image));
}

TEST(TestImageSignerHashOnly, hashes_empty_image)
{
    application::ImageSignerHashOnly signer;

    EXPECT_THAT(signer.ImageSignature({}), testing::ElementsAre(
                                               0xe3, 0xb0, 0xc4, 0x42, 0x98, 0xfc, 0x1c, 0x14,
                                               0x9a, 0xfb, 0xf4, 0xc8, 0x99, 0x6f, 0xb9, 0x24,
                                               0x27, 0xae, 0x41, 0xe4, 0x64, 0x9b, 0x93, 0x4c,
                                               0xa4, 0x95, 0x99, 0x1b, 0x78, 0x52, 0xb8, 0x55));
}
