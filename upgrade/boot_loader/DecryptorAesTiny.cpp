#include "upgrade/boot_loader/DecryptorAesTiny.hpp"
#include "infra/util/ReallyAssert.hpp"

extern "C"
{
#include "crypto/tiny-aes128/TinyAes.h"
}

namespace application
{
    DecryptorAesTiny::DecryptorAesTiny(infra::ConstByteRange key)
        : currentStreamBlock()
        , counter()
    {
        really_assert(key.size() == blockLength);
        AES128_init(&context, key.begin());
    }

    infra::ByteRange DecryptorAesTiny::StateBuffer()
    {
        return infra::MakeByteRange(counter);
    }

    void DecryptorAesTiny::Reset()
    {
        currentStreamBlockOffset = 0;
    }

    void DecryptorAesTiny::DecryptPart(infra::ByteRange data)
    {
        while (!data.empty())
        {
            if (currentStreamBlockOffset == 0)
            {
                AES128_ECB_encrypt_context(&context, counter.data(), currentStreamBlock.data());
                IncreaseCounter();
            }

            data.front() ^= currentStreamBlock[currentStreamBlockOffset];
            data.pop_front();
            ++currentStreamBlockOffset;

            if (currentStreamBlockOffset == currentStreamBlock.size())
                currentStreamBlockOffset = 0;
        }
    }

    void DecryptorAesTiny::IncreaseCounter()
    {
        for (std::size_t i = counter.size(); i != 0; --i)
            if (++counter[i - 1] != 0)
                break;
    }

    bool DecryptorAesTiny::DecryptAndAuthenticate(infra::ByteRange data)
    {
        DecryptPart(data);

        return true;
    }
}
