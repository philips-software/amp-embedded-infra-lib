#include "hal/synchronous_interfaces/test_doubles/SynchronousFixedRandomDataGenerator.hpp"
#include "upgrade/pack_builder/ImageEncryptorAes.hpp"
#include "gmock/gmock.h"

extern "C"
{
#include "crypto/tiny-aes128/TinyAes.h"
}

class ImageEncryptorAesTest
    : public testing::Test
{
public:
    ImageEncryptorAesTest()
        : randomDataGenerator(std::vector<uint8_t>{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 })
        , encryptor(randomDataGenerator, aesKey)
    {}

    hal::SynchronousFixedRandomDataGenerator randomDataGenerator;
    application::ImageEncryptorAes encryptor;

    const std::array<uint8_t, 16> aesKey{ { 0x50, 0x8b, 0xa9, 0xd4, 0x81, 0x50, 0x64, 0xcb,
        0xf2, 0x9b, 0xde, 0xf3, 0x7f, 0x6a, 0x54, 0x3e } };
};

TEST_F(ImageEncryptorAesTest, Encrypt)
{
    EXPECT_EQ((std::vector<uint8_t>{
                  0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                  0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
                  0x22, 0x40, 0xf8, 0x03 }),
        encryptor.Secure(std::vector<uint8_t>{ 1, 2, 3, 4 }));
}

TEST_F(ImageEncryptorAesTest, encryption_check_does_not_change_legacy_aes_key)
{
    const std::array<uint8_t, 16> key{};
    std::array<uint8_t, 16> input{};
    std::array<uint8_t, 16> before{};
    std::array<uint8_t, 16> after{};
    AES128_ECB_encrypt(input.data(), key.data(), before.data());

    encryptor.Secure(std::vector<uint8_t>{ 1, 2, 3, 4 });
    AES128_ECB_encrypt(input.data(), nullptr, after.data());

    EXPECT_THAT(after, testing::ElementsAreArray(before));
}

TEST_F(ImageEncryptorAesTest, encrypting_empty_input_returns_only_the_counter)
{
    EXPECT_THAT(encryptor.Secure({}), testing::ElementsAre(
                                          0, 1, 2, 3, 4, 5, 6, 7,
                                          8, 9, 10, 11, 12, 13, 14, 15));
}

#ifndef EMIL_MUTATION_TESTING
TEST_F(ImageEncryptorAesTest, rejects_invalid_key_length)
{
    const std::array<uint8_t, 15> invalidKey{};
    application::ImageEncryptorAes invalidEncryptor(randomDataGenerator, invalidKey);

    EXPECT_DEATH(invalidEncryptor.Secure({ 1, 2, 3, 4 }), "");
}
#endif

TEST(ImageEncryptorAesCompatibilityTest, encrypts_multiple_blocks)
{
    const std::array<uint8_t, 16> key{
        0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6,
        0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c
    };
    hal::SynchronousFixedRandomDataGenerator randomDataGenerator(std::vector<uint8_t>{
        0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7,
        0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff });
    application::ImageEncryptorAes encryptor(randomDataGenerator, key);

    EXPECT_THAT(encryptor.Secure({ 0x6b, 0xc1, 0xbe, 0xe2, 0x2e, 0x40, 0x9f, 0x96,
                    0xe9, 0x3d, 0x7e, 0x11, 0x73, 0x93, 0x17, 0x2a,
                    0xae, 0x2d, 0x8a, 0x57, 0x1e, 0x03, 0xac, 0x9c,
                    0x9e, 0xb7, 0x6f, 0xac, 0x45, 0xaf, 0x8e, 0x51 }),
        testing::ElementsAre(
            0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7,
            0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff,
            0x87, 0x4d, 0x61, 0x91, 0xb6, 0x20, 0xe3, 0x26,
            0x1b, 0xef, 0x68, 0x64, 0x99, 0x0d, 0xb6, 0xce,
            0x98, 0x06, 0xf6, 0x6b, 0x79, 0x70, 0xfd, 0xff,
            0x86, 0x17, 0x18, 0x7b, 0xb9, 0xff, 0xfd, 0xff));
}
