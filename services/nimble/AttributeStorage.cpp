#include "services/nimble/AttributeStorage.hpp"
#include "infra/util/ReallyAssert.hpp"
#include <algorithm>

namespace services
{

    AttributeStorage::AttributeStorage(infra::BoundedVector<AttributeStorageEntry>& entries, infra::ByteRange storage)
        : entries(entries)
        , storage(storage)
    {
        really_assert(storage.size() % alignment == 0);
    }

    void AttributeStorage::Create(services::AttAttribute::Handle handle, std::size_t size)
    {
        really_assert(size > 0);
        really_assert(!entries.full());
        really_assert(Find(handle) == entries.cend());
        really_assert(handle != 0);
        auto allocated = Allocate(size);
        std::fill(allocated.begin(), allocated.end(), 0);
        entries.emplace_back(handle, allocated);
    }

    bool AttributeStorage::Write(services::AttAttribute::Handle handle, infra::ConstByteRange data)
    {
        auto entry = Find(handle);

        if (entry == entries.cend() || entry->data.size() < data.size())
            return false;

        std::copy(data.begin(), data.end(), entry->data.begin());
        entry->populated = data.size();

        return true;
    }

    std::optional<infra::ConstByteRange> AttributeStorage::Read(services::AttAttribute::Handle handle) const
    {
        const auto entry = Find(handle);
        if (entry == entries.cend())
            return std::nullopt;
        return infra::ConstByteRange(entry->data.begin(), entry->data.begin() + entry->populated);
    }

    std::size_t AttributeStorage::RoundUpToAlignedSize(std::size_t size) const
    {
        really_assert(size < (SIZE_MAX - alignment));
        return ((size + alignment - 1) / alignment) * alignment;
    }

    infra::ByteRange AttributeStorage::Allocate(std::size_t size)
    {
        auto allocationTotalSize = RoundUpToAlignedSize(size);
        really_assert(storage.size() >= allocationTotalSize);
        auto result = infra::MakeRange(storage.begin(), storage.begin() + size);
        storage.pop_front(allocationTotalSize);
        return result;
    }

    AttributeStorage::AttributeStorageEntry* AttributeStorage::Find(services::AttAttribute::Handle handle)
    {
        return std::find_if(entries.begin(), entries.end(), [handle](auto& entry)
            {
                return entry.handle == handle;
            });
    }

    const AttributeStorage::AttributeStorageEntry* AttributeStorage::Find(services::AttAttribute::Handle handle) const
    {
        return std::find_if(entries.cbegin(), entries.cend(), [handle](const auto& entry)
            {
                return entry.handle == handle;
            });
    }
}
