#include "services/util/SesameSecured.hpp"
#include "infra/util/ReallyAssert.hpp"
#include <algorithm>

namespace services
{
    namespace
    {
        void FillWithRandomData(infra::BoundedVector<uint8_t>& vector, hal::SynchronousRandomDataGenerator& randomDataGenerator)
        {
            vector.resize(vector.max_size());
            randomDataGenerator.GenerateRandomData(infra::MakeRange(vector));
        }
    }

    sesame_security::SymmetricKeyFile GenerateSymmetricKeys(hal::SynchronousRandomDataGenerator& randomDataGenerator)
    {
        sesame_security::SymmetricKeyFile keys;

        FillWithRandomData(keys.sendBySelf.key, randomDataGenerator);
        FillWithRandomData(keys.sendBySelf.iv, randomDataGenerator);
        FillWithRandomData(keys.sendByOther.key, randomDataGenerator);
        FillWithRandomData(keys.sendByOther.iv, randomDataGenerator);

        return keys;
    }

    sesame_security::SymmetricKeyFile ReverseDirection(const sesame_security::SymmetricKeyFile& keys)
    {
        return { keys.sendByOther, keys.sendBySelf };
    }

    SesameSecured::KeyMaterial ConvertKeyMaterial(const sesame_security::SymmetricKeyFile& keyMaterial)
    {
        SesameSecured::KeyMaterial result;

        infra::Copy(infra::MakeRange(keyMaterial.sendBySelf.key), infra::MakeRange(result.sendKey));
        infra::Copy(infra::MakeRange(keyMaterial.sendBySelf.iv), infra::MakeRange(result.sendIv));
        infra::Copy(infra::MakeRange(keyMaterial.sendByOther.key), infra::MakeRange(result.receiveKey));
        infra::Copy(infra::MakeRange(keyMaterial.sendByOther.iv), infra::MakeRange(result.receiveIv));

        return result;
    }

    SesameSecured::SesameSecured(StorageBase& storage, AesGcmEncryptors& encryptors, Sesame& delegate,
        const KeyMaterial& keyMaterial)
        : SesameObserver(delegate)
        , sendEncryption(encryptors.sendEncryption)
        , receiveEncryption(encryptors.receiveEncryption)
        , sendBuffer(storage.sendBuffer)
        , initialSendKey(keyMaterial.sendKey)
        , initialSendIv(keyMaterial.sendIv)
        , initialReceiveKey(keyMaterial.receiveKey)
        , initialReceiveIv(keyMaterial.receiveIv)
        , redReceive(storage.redReceiveBuffer)
        , blueReceive(storage.blueReceiveBuffer)
    {
        SetSendKey(initialSendKey, initialSendIv);
        SetReceiveKey(initialReceiveKey, initialReceiveIv);
    }

    SesameSecured::SesameSecured(StorageBase& storage, AesGcmEncryptors& encryptors, Sesame& delegate, const sesame_security::SymmetricKeyFile& keyMaterial)
        : SesameSecured(storage, encryptors, delegate, ConvertKeyMaterial(keyMaterial))
    {}

    void SesameSecured::ChannelIvs::Set(const IvType& redIv)
    {
        red = redIv;
        blue = redIv;
        blue.front() ^= 0x80;
    }

    SesameSecured::IvType& SesameSecured::ChannelIvs::For(SesameChannel channel)
    {
        return channel == SesameChannel::blue ? blue : red;
    }

    SesameSecured::ReceiveChannel::ReceiveChannel(infra::BoundedVector<uint8_t>& buffer)
        : buffer(buffer)
        , bufferReader([this]()
              {
                  ReleaseReceivedReader();
              })
    {}

    void SesameSecured::ReceiveChannel::ReleaseReceivedReader()
    {
        // Releasing the reader lets the lower layer forward the next message of this channel into bufferReader.
        // Move it out first, so that a re-entrant ReceivedMessage() assigns to an empty receivedReader
        // instead of having its assignment overwritten while this SharedPtr is being reset.
        auto reader = std::move(receivedReader);
    }

    void SesameSecured::SetSendKey(const KeyType& newSendKey, const IvType& newSendIv)
    {
        sendEncryption.EncryptWithKey(newSendKey);
        sendIvs.Set(newSendIv);
    }

    void SesameSecured::SetReceiveKey(const KeyType& newReceiveKey, const IvType& newReceiveIv)
    {
        receiveEncryption.DecryptWithKey(newReceiveKey);
        receiveIvs.Set(newReceiveIv);
    }

    void SesameSecured::Initialized()
    {
        integrityCheckFailed = false;
        integrityCheckFailedTimer.Cancel();
        SetSendKey(initialSendKey, initialSendIv);
        SetReceiveKey(initialReceiveKey, initialReceiveIv);
        GetObserver().Initialized();
    }

    void SesameSecured::RequestSendMessage(std::size_t size, SesameChannel channel)
    {
        really_assert(size <= MaxSendMessageSize());
        requestedSendSizes[static_cast<std::size_t>(channel)] = size;
        SesameObserver::Subject().RequestSendMessage(size + blockSize, channel);
    }

    std::size_t SesameSecured::MaxSendMessageSize() const
    {
        return std::min(SesameObserver::Subject().MaxSendMessageSize(), sendBuffer.max_size()) - blockSize;
    }

    void SesameSecured::Reset()
    {
        SesameObserver::Subject().Reset();
    }

    void SesameSecured::ResetReading()
    {
        SesameObserver::Subject().ResetReading();
    }

    void SesameSecured::SendMessageStreamAvailable(infra::SharedPtr<infra::StreamWriter>&& writer, SesameChannel channel)
    {
        sendWriter = std::move(writer);
        sendChannel = channel;
        GetObserver().SendMessageStreamAvailable(sendBufferWriter.Emplace(std::in_place, sendBuffer, requestedSendSizes[static_cast<std::size_t>(channel)]), channel);
    }

    void SesameSecured::ReceivedMessage(infra::SharedPtr<infra::StreamReaderWithRewinding>&& reader, SesameChannel channel)
    {
        if (integrityCheckFailed)
        {
            // If a message with a failed integrity check is followed by another message instead of a reset,
            // then the integrity failure was not due to a truncated message
            ReportIntegrityCheckFailed();
            return;
        }

        infra::DataInputStream::WithErrorPolicy stream(*reader);

        if (stream.Available() < blockSize)
            return;

        auto& receive = ReceiveChannelFor(channel);
        auto& receiveBuffer = receive.buffer;
        auto& receiveIv = receiveIvs.For(channel);
        really_assert(receive.bufferReader.Allocatable());

        const auto encryptedPayloadSize = stream.Available();
        really_assert(encryptedPayloadSize <= receiveBuffer.max_size());
        receiveBuffer.resize(encryptedPayloadSize);
        stream >> infra::MakeRange(receiveBuffer);

        if (!receiveEncryption.Decrypt(receiveIv, infra::MakeRange(receiveBuffer)))
        {
            integrityCheckFailed = true;
            integrityCheckFailedTimer.Start(std::chrono::seconds(1), [this]()
                {
                    // If a message with a failed integrity check that message could have
                    // been a truncated message. However, if that message was terminated by a 0,
                    // but not followed by an init message, then this was not a truncated message
                    ReportIntegrityCheckFailed();
                });
            return;
        }

        receiveBuffer.resize(receiveBuffer.size() - blockSize);

        IncreaseIv(receiveIv);

        receive.receivedReader = std::move(reader);
        Sesame::GetObserver().ReceivedMessage(receive.bufferReader.Emplace(receiveBuffer), channel);
    }

    SesameSecured::ReceiveChannel& SesameSecured::ReceiveChannelFor(SesameChannel channel)
    {
        return channel == SesameChannel::blue ? blueReceive : redReceive;
    }

    void SesameSecured::SendMessageStreamReleased()
    {
        if (!sendBuffer.empty())
        {
            auto& sendIv = sendIvs.For(sendChannel);
            sendBuffer.resize(sendBuffer.size() + blockSize);
            sendEncryption.Encrypt(sendIv, infra::MakeRange(sendBuffer));

            infra::DataOutputStream::WithErrorPolicy stream(*sendWriter);
            stream << infra::MakeRange(sendBuffer);
            sendBuffer.clear();
            IncreaseIv(sendIv);
        }

        sendWriter = nullptr;
    }

    void SesameSecured::IncreaseIv(infra::ByteRange iv) const
    {
        for (auto i = iv.begin() + iv.size(); i != iv.begin(); --i)
            if (++*std::prev(i) != 0)
                break;
    }

    void SesameSecured::ReportIntegrityCheckFailed()
    {
        IntegritySubject::NotifyObservers([](auto& observer)
            {
                observer.IntegrityCheckFailed();
            });
    }
}
