#include "upgrade/boot_loader/DecryptorAesMbedTls.hpp"
#include "upgrade/boot_loader/DecryptorAesTiny.hpp"
#include "gmock/gmock.h"

extern "C"
{
#include "crypto/tiny-aes128/TinyAes.h"
}

class DecryptorAesTest
    : public testing::Test
{
public:
    DecryptorAesTest()
        : key(std::vector<uint8_t>{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 })
        , decryptorTiny(key)
        , decryptorMbedTls(key)
    {
        decryptorTiny.Reset();
        decryptorMbedTls.Reset();
    }

    std::vector<uint8_t> key;
    application::DecryptorAesTiny decryptorTiny;
    application::DecryptorAesMbedTls decryptorMbedTls;
};

TEST_F(DecryptorAesTest, DecryptPartSmall)
{
    std::vector<uint8_t> dataTiny{ 1, 2, 3, 4 };
    std::vector<uint8_t> dataMbedTls{ 1, 2, 3, 4 };

    decryptorTiny.DecryptPart(dataTiny);
    decryptorMbedTls.DecryptPart(dataMbedTls);

    EXPECT_EQ((std::vector<uint8_t>{ 0xc7, 0xa3, 0x38, 0x33 }), dataTiny);
    EXPECT_EQ((std::vector<uint8_t>{ 0xc7, 0xa3, 0x38, 0x33 }), dataMbedTls);
}

TEST_F(DecryptorAesTest, DecryptPartLarge)
{
    std::vector<uint8_t> dataTiny{ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };
    std::vector<uint8_t> dataMbedTls{ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };

    decryptorTiny.DecryptPart(dataTiny);
    decryptorMbedTls.DecryptPart(dataMbedTls);

    EXPECT_EQ((std::vector<uint8_t>{
                  0xc7, 0xa3, 0x38, 0x33, 0x82, 0x89, 0x5c, 0x8a,
                  0x66, 0x45, 0x8a, 0x6e, 0xac, 0xc6, 0xd7, 0x69,
                  0x72, 0x44, 0x10, 0x91, 0x90, 0xc6, 0xb3, 0x16,
                  0x40, 0x71, 0xb6, 0xef, 0x68, 0xfa, 0x22, 0x1a }),
        dataTiny);
    EXPECT_EQ((std::vector<uint8_t>{
                  0xc7, 0xa3, 0x38, 0x33, 0x82, 0x89, 0x5c, 0x8a,
                  0x66, 0x45, 0x8a, 0x6e, 0xac, 0xc6, 0xd7, 0x69,
                  0x72, 0x44, 0x10, 0x91, 0x90, 0xc6, 0xb3, 0x16,
                  0x40, 0x71, 0xb6, 0xef, 0x68, 0xfa, 0x22, 0x1a }),
        dataMbedTls);
}

TEST_F(DecryptorAesTest, decrypting_partial_blocks_preserves_stream_position)
{
    std::array<uint8_t, 32> data{
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16
    };

    decryptorMbedTls.DecryptPart(infra::ByteRange(data.data(), data.data() + 4));
    decryptorMbedTls.DecryptPart(infra::ByteRange(data.data() + 4, data.data() + 13));
    decryptorMbedTls.DecryptPart(infra::ByteRange(data.data() + 13, data.data() + data.size()));

    EXPECT_THAT(data, testing::ElementsAre(
                          0xc7, 0xa3, 0x38, 0x33, 0x82, 0x89, 0x5c, 0x8a,
                          0x66, 0x45, 0x8a, 0x6e, 0xac, 0xc6, 0xd7, 0x69,
                          0x72, 0x44, 0x10, 0x91, 0x90, 0xc6, 0xb3, 0x16,
                          0x40, 0x71, 0xb6, 0xef, 0x68, 0xfa, 0x22, 0x1a));
}

TEST(DecryptorAesMbedTlsTest, interleaved_decryptors_use_their_own_keys)
{
    const std::array<uint8_t, 16> firstKey{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
    const std::array<uint8_t, 16> secondKey{};
    application::DecryptorAesMbedTls first(firstKey);
    application::DecryptorAesMbedTls second(secondKey);
    std::array<uint8_t, 16> firstData{};
    std::array<uint8_t, 16> secondData{};

    first.DecryptPart(infra::ByteRange(firstData.data(), firstData.data() + 8));
    second.DecryptPart(infra::ByteRange(secondData.data(), secondData.data() + 8));
    first.DecryptPart(infra::ByteRange(firstData.data() + 8, firstData.data() + firstData.size()));
    second.DecryptPart(infra::ByteRange(secondData.data() + 8, secondData.data() + secondData.size()));

    EXPECT_THAT(firstData, testing::ElementsAre(
                               0xc6, 0xa1, 0x3b, 0x37, 0x87, 0x8f, 0x5b, 0x82,
                               0x6f, 0x4f, 0x81, 0x62, 0xa1, 0xc8, 0xd8, 0x79));
    EXPECT_THAT(secondData, testing::ElementsAre(
                                0x66, 0xe9, 0x4b, 0xd4, 0xef, 0x8a, 0x2c, 0x3b,
                                0x88, 0x4c, 0xfa, 0x59, 0xca, 0x34, 0x2b, 0x2e));
}

TEST(DecryptorAesTinyTest, interleaved_decryptors_use_their_own_keys)
{
    const std::array<uint8_t, 16> firstKey{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
    const std::array<uint8_t, 16> secondKey{};
    application::DecryptorAesTiny first(firstKey);
    application::DecryptorAesTiny second(secondKey);
    std::array<uint8_t, 32> firstData{};
    std::array<uint8_t, 32> secondData{};
    application::DecryptorAesMbedTls firstReference(firstKey);
    application::DecryptorAesMbedTls secondReference(secondKey);
    std::array<uint8_t, 32> firstExpected{};
    std::array<uint8_t, 32> secondExpected{};
    firstReference.DecryptPart(firstExpected);
    secondReference.DecryptPart(secondExpected);

    first.DecryptPart(infra::ByteRange(firstData.data(), firstData.data() + 8));
    second.DecryptPart(infra::ByteRange(secondData.data(), secondData.data() + 16));
    first.DecryptPart(infra::ByteRange(firstData.data() + 8, firstData.data() + firstData.size()));
    second.DecryptPart(infra::ByteRange(secondData.data() + 16, secondData.data() + secondData.size()));

    EXPECT_THAT(firstData, testing::ElementsAreArray(firstExpected));
    EXPECT_THAT(secondData, testing::ElementsAreArray(secondExpected));
}

TEST(TinyAesTest, legacy_ecb_key_is_not_changed_by_context_operations)
{
    const std::array<uint8_t, 16> key{ 0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6, 0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c };
    const std::array<uint8_t, 16> otherKey{};
    std::array<uint8_t, 16> plain{ 0x6b, 0xc1, 0xbe, 0xe2, 0x2e, 0x40, 0x9f, 0x96, 0xe9, 0x3d, 0x7e, 0x11, 0x73, 0x93, 0x17, 0x2a };
    std::array<uint8_t, 16> encrypted{};
    std::array<uint8_t, 16> decrypted{};
    std::array<uint8_t, 16> otherOutput{};
    AES128_Context context;

    AES128_ECB_encrypt(plain.data(), key.data(), encrypted.data());
    AES128_init(&context, otherKey.data());
    AES128_ECB_encrypt_context(&context, plain.data(), otherOutput.data());
    AES128_ECB_decrypt(encrypted.data(), nullptr, decrypted.data());

    EXPECT_THAT(encrypted, testing::ElementsAre(0x3a, 0xd7, 0x7b, 0xb4, 0x0d, 0x7a, 0x36, 0x60, 0xa8, 0x9e, 0xca, 0xf3, 0x24, 0x66, 0xef, 0x97));
    EXPECT_THAT(decrypted, testing::ElementsAreArray(plain));
}

TEST(TinyAesTest, legacy_cbc_continues_across_calls)
{
    const std::array<uint8_t, 16> key{ 0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6, 0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c };
    const std::array<uint8_t, 16> iv{ 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f };
    const std::array<uint8_t, 32> plain{
        0x6b, 0xc1, 0xbe, 0xe2, 0x2e, 0x40, 0x9f, 0x96, 0xe9, 0x3d, 0x7e, 0x11, 0x73, 0x93, 0x17, 0x2a,
        0xae, 0x2d, 0x8a, 0x57, 0x1e, 0x03, 0xac, 0x9c, 0x9e, 0xb7, 0x6f, 0xac, 0x45, 0xaf, 0x8e, 0x51
    };
    auto input = plain;
    std::array<uint8_t, 32> encrypted{};
    std::array<uint8_t, 32> decrypted{};

    AES128_CBC_encrypt_buffer(encrypted.data(), input.data(), 16, key.data(), iv.data());
    AES128_CBC_encrypt_buffer(encrypted.data() + 16, input.data() + 16, 16, nullptr, nullptr);
    AES128_CBC_decrypt_buffer(decrypted.data(), encrypted.data(), 16, key.data(), iv.data());
    AES128_CBC_decrypt_buffer(decrypted.data() + 16, encrypted.data() + 16, 16, nullptr, nullptr);

    EXPECT_THAT(encrypted, testing::ElementsAre(
                               0x76, 0x49, 0xab, 0xac, 0x81, 0x19, 0xb2, 0x46, 0xce, 0xe9, 0x8e, 0x9b, 0x12, 0xe9, 0x19, 0x7d,
                               0x50, 0x86, 0xcb, 0x9b, 0x50, 0x72, 0x19, 0xee, 0x95, 0xdb, 0x11, 0x3a, 0x91, 0x76, 0x78, 0xb2));
    EXPECT_THAT(decrypted, testing::ElementsAreArray(plain));
}
