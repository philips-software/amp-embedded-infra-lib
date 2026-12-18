#include "upgrade/boot_loader/VerifierHashOnly.hpp"
#include "infra/util/ReallyAssert.hpp"
#include "psa/crypto.h"

namespace application
{
    bool VerifierHashOnly::IsValid(hal::SynchronousFlash& flash, const hal::SynchronousFlash::Range& signature, const hal::SynchronousFlash::Range& data) const
    {
        std::array<uint8_t, 32> messageHash = Hash(flash, data);
        std::array<uint8_t, 32> storedHash;

        if (signature.second - signature.first != storedHash.size())
            return false;

        flash.ReadBuffer(storedHash, signature.first);

        return messageHash == storedHash;
    }

    std::array<uint8_t, 32> VerifierHashOnly::Hash(hal::SynchronousFlash& flash, const hal::SynchronousFlash::Range& data) const
    {
        std::array<uint8_t, 32> hash;

        psa_hash_operation_t operation = PSA_HASH_OPERATION_INIT;
        really_assert(psa_hash_setup(&operation, PSA_ALG_SHA_256) == PSA_SUCCESS);

        auto message = data.first;
        while (message != data.second)
        {
            std::array<uint8_t, 256> buffer;
            auto size = std::min<std::size_t>(buffer.size(), data.second - message);
            flash.ReadBuffer(infra::ByteRange(buffer.data(), buffer.data() + size), message);
            really_assert(psa_hash_update(&operation, buffer.data(), size) == PSA_SUCCESS);
            message += size;
        }

        std::size_t hashLength = 0;
        really_assert(psa_hash_finish(&operation, hash.data(), hash.size(), &hashLength) == PSA_SUCCESS);

        return hash;
    }
}
