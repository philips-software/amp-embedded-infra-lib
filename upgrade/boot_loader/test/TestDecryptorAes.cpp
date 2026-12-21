#include "upgrade/boot_loader/DecryptorAesMbedTls.hpp"
#include "upgrade/boot_loader/DecryptorAesTiny.hpp"
#include "gmock/gmock.h"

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
