#include "services/util/AesMbedTls.hpp"
#include "gmock/gmock.h"

class Aes128CtrMbedTlsTest
    : public testing::Test
{
public:
    Aes128CtrMbedTlsTest()
    {
        aes128CtrMbedTls.SetKey(key);
    }

    std::array<uint8_t, 16> key{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
    std::array<uint8_t, 16> counter{ 0 };
    std::array<uint8_t, 4> input{ 1, 2, 3, 4 };
    std::array<uint8_t, 4> output{ 0 };
    services::Aes128CtrMbedTls aes128CtrMbedTls;
};

TEST_F(Aes128CtrMbedTlsTest, should_encrypt_input)
{
    aes128CtrMbedTls.Encrypt(counter, infra::MakeConstByteRange(input), infra::MakeByteRange(output));

    EXPECT_EQ((std::array<uint8_t, 4>{
                  0xc7, 0xa3, 0x38, 0x33 }),
        output);
}

TEST_F(Aes128CtrMbedTlsTest, should_return_different_result_for_same_input)
{
    aes128CtrMbedTls.Encrypt(counter, infra::MakeConstByteRange(input), infra::MakeByteRange(output));
    aes128CtrMbedTls.Encrypt(counter, infra::MakeConstByteRange(input), infra::MakeByteRange(output));

    EXPECT_EQ((std::array<uint8_t, 4>{
                  0x72, 0x44, 0x10, 0x91 }),
        output);
}

TEST(Aes128CtrMbedTlsCompatibilityTest, encrypts_nist_ctr_fixture_and_advances_counter)
{
    const std::array<uint8_t, 16> key{
        0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6,
        0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c
    };
    std::array<uint8_t, 16> counter{
        0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7,
        0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff
    };
    const std::array<uint8_t, 32> input{
        0x6b, 0xc1, 0xbe, 0xe2, 0x2e, 0x40, 0x9f, 0x96,
        0xe9, 0x3d, 0x7e, 0x11, 0x73, 0x93, 0x17, 0x2a,
        0xae, 0x2d, 0x8a, 0x57, 0x1e, 0x03, 0xac, 0x9c,
        0x9e, 0xb7, 0x6f, 0xac, 0x45, 0xaf, 0x8e, 0x51
    };
    std::array<uint8_t, 32> output{};
    services::Aes128CtrMbedTls aes;
    aes.SetKey(key);

    aes.Encrypt(counter, input, output);

    EXPECT_THAT(output, testing::ElementsAre(
                            0x87, 0x4d, 0x61, 0x91, 0xb6, 0x20, 0xe3, 0x26,
                            0x1b, 0xef, 0x68, 0x64, 0x99, 0x0d, 0xb6, 0xce,
                            0x98, 0x06, 0xf6, 0x6b, 0x79, 0x70, 0xfd, 0xff,
                            0x86, 0x17, 0x18, 0x7b, 0xb9, 0xff, 0xfd, 0xff));
    EXPECT_THAT(counter, testing::ElementsAre(
                             0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7,
                             0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xff, 0x01));
}
