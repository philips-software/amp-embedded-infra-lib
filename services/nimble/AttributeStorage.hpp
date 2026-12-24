#ifndef SERVICES_ATTRIBUTE_STORAGE_HPP
#define SERVICES_ATTRIBUTE_STORAGE_HPP

#include "infra/util/BoundedVector.hpp"
#include "infra/util/ByteRange.hpp"
#include "infra/util/WithStorage.hpp"
#include "services/ble/Gatt.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>

namespace services
{
    class AttributeStorage
    {
        struct AttributeStorageEntry
        {
            explicit AttributeStorageEntry(services::AttAttribute::Handle handle, infra::ByteRange data)
                : handle(handle)
                , data(data)
            {}

            services::AttAttribute::Handle handle;
            infra::ByteRange data;
            std::size_t populated = 0;
        };

        static constexpr std::size_t alignment = alignof(std::max_align_t);

    public:
        template<std::size_t NumberOfEntries, std::size_t storageSize>
        using WithStorage = infra::WithStorage<
            infra::WithStorage<AttributeStorage, infra::BoundedVector<AttributeStorageEntry>::WithMaxSize<NumberOfEntries>>,
            std::array<uint8_t, storageSize>>;

        explicit AttributeStorage(infra::BoundedVector<AttributeStorageEntry>& entries, infra::ByteRange storage);

        void Create(services::AttAttribute::Handle handle, std::size_t size);
        bool Write(services::AttAttribute::Handle handle, infra::ConstByteRange data);
        std::optional<infra::ConstByteRange> Read(services::AttAttribute::Handle handle) const;

    private:
        std::size_t RoundUpToAlignedSize(std::size_t size) const;
        infra::ByteRange Allocate(std::size_t size);
        AttributeStorageEntry* Find(services::AttAttribute::Handle handle);
        const AttributeStorageEntry* Find(services::AttAttribute::Handle handle) const;

    private:
        infra::BoundedVector<AttributeStorageEntry>& entries;
        infra::ByteRange storage;
    };
}

#endif // SERVICES_ATTRIBUTE_STORAGE_HPP
