#ifndef SERVICES_SESAME_SECURED_HPP
#define SERVICES_SESAME_SECURED_HPP

#include "generated/echo/SesameSecurity.pb.hpp"
#include "infra/stream/BoundedVectorInputStream.hpp"
#include "infra/stream/BoundedVectorOutputStream.hpp"
#include "infra/stream/LimitedOutputStream.hpp"
#include "infra/timer/Timer.hpp"
#include "infra/util/BoundedVector.hpp"
#include "infra/util/SharedOptional.hpp"
#include "infra/util/WithStorage.hpp"
#include "services/util/Sesame.hpp"
#include "services/util/SesameCrypto.hpp"

namespace services
{
    sesame_security::SymmetricKeyFile GenerateSymmetricKeys(hal::SynchronousRandomDataGenerator& randomDataGenerator);
    sesame_security::SymmetricKeyFile ReverseDirection(const sesame_security::SymmetricKeyFile& keys);

    class IntegritySubject;

    class IntegrityObserver
        : public infra::Observer<IntegrityObserver, IntegritySubject>
    {
    public:
        using infra::Observer<IntegrityObserver, IntegritySubject>::Observer;

        virtual void IntegrityCheckFailed() = 0;
    };

    class IntegritySubject
        : public infra::Subject<IntegrityObserver>
    {};

    class SesameSecured
        : public Sesame
        , public IntegritySubject
        , private SesameObserver
    {
    public:
        using Sesame::RequestSendMessage;

        static constexpr std::size_t keySize = AesGcmEncryption::keySize;
        static constexpr std::size_t blockSize = AesGcmEncryption::blockSize;
        static constexpr std::size_t ivSize = AesGcmEncryption::ivSize;
        using KeyType = std::array<uint8_t, keySize>;
        using IvType = std::array<uint8_t, ivSize>;

        template<std::size_t Size>
        static constexpr std::size_t encodedMessageSize = Size + blockSize;

        struct StorageBase
        {
            infra::BoundedVector<uint8_t>& sendBuffer;
            infra::BoundedVector<uint8_t>& receiveBuffer;
        };

        template<std::size_t MessageSize>
        struct Storage
            : StorageBase
        {
            Storage();

            infra::BoundedVector<uint8_t>::WithMaxSize<encodedMessageSize<MessageSize>> sendBufferStorage;
            infra::BoundedVector<uint8_t>::WithMaxSize<encodedMessageSize<MessageSize>> receiveBufferStorage;
        };

        struct KeyMaterial
        {
            KeyType sendKey;
            IvType sendIv;
            KeyType receiveKey;
            IvType receiveIv;
        };

        template<std::size_t MessageSize>
        using WithMessageSize = infra::WithStorage<SesameSecured, Storage<MessageSize>>;

        SesameSecured(StorageBase& storage, AesGcmEncryptors& encryptors, Sesame& delegate, const KeyMaterial& keyMaterial);
        SesameSecured(StorageBase& storage, AesGcmEncryptors& encryptors, Sesame& delegate, const sesame_security::SymmetricKeyFile& keyMaterial);

        void SetSendKey(const KeyType& newSendKey, const IvType& newSendIv);
        void SetReceiveKey(const KeyType& newReceiveKey, const IvType& newReceiveIv);

        // Implementation of Sesame
        void Initialized() override;
        void RequestSendMessage(std::size_t size, SesameChannel channel) override;
        std::size_t MaxSendMessageSize() const override;
        void Reset() override;
        void ResetReading() override;

    private:
        // Implementation of SesameObserver
        void SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer, SesameChannel channel) override;
        void ReceivedMessage(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader, SesameChannel channel) override;

        void ActivateSendKey();
        void SendMessageStreamReleased();
        void ReleaseReceivedReader();
        void IncreaseIv(infra::ByteRange iv) const;
        void ReportIntegrityCheckFailed();

    private:
        AesGcmEncryption& sendEncryption;
        AesGcmEncryption& receiveEncryption;
        infra::BoundedVector<uint8_t>& sendBuffer;
        std::array<uint8_t, keySize> initialSendKey;
        std::array<uint8_t, ivSize> initialSendIv;
        std::array<uint8_t, ivSize> sendIv;
        infra::SharedPtr<infra::StreamWriter> sendWriter;
        infra::NotifyingSharedOptional<infra::LimitedStreamWriter::WithOutput<infra::BoundedVectorStreamWriter>> sendBufferWriter{ [this]
            {
                SendMessageStreamReleased();
            } };
        std::size_t requestedSendSize = 0;

        infra::BoundedVector<uint8_t>& receiveBuffer;
        std::array<uint8_t, keySize> initialReceiveKey;
        std::array<uint8_t, ivSize> initialReceiveIv;
        std::array<uint8_t, ivSize> receiveIv;
        infra::SharedPtr<infra::StreamReaderWithRewinding> receivedReader;
        infra::NotifyingSharedOptional<infra::BoundedVectorInputStreamReader> receiveBufferReader{ [this]
            {
                ReleaseReceivedReader();
            } };
        bool integrityCheckFailed = false;
        infra::TimerSingleShot integrityCheckFailedTimer;
    };

    SesameSecured::KeyMaterial ConvertKeyMaterial(const sesame_security::SymmetricKeyFile& keyMaterial);

    //// Implementation ////

    template<std::size_t MessageSize>
    SesameSecured::Storage<MessageSize>::Storage()
        : StorageBase{ sendBufferStorage, receiveBufferStorage }
    {}
}

#endif
