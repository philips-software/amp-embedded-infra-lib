#ifndef SERVICES_UTIL_ECHO_INSTANTIATION_SECURED_HPP
#define SERVICES_UTIL_ECHO_INSTANTIATION_SECURED_HPP

#include "protobuf/echo/EchoErrorPolicy.hpp"
#include "services/util/EchoOnSesame.hpp"
#include "services/util/EchoPolicyDiffieHellman.hpp"
#include "services/util/EchoPolicySymmetricKey.hpp"
#include "services/util/SesameInstantiation.hpp"
#include "services/util/SesameInstantiationSecured.hpp"
#include <utility>
#ifdef EMIL_USE_MBEDTLS
#include "services/util/SesameCryptoMbedTls.hpp"
#endif

namespace main_
{
    struct EchoOnSesameSecured
    {
        template<class... Args>
        EchoOnSesameSecured(services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory, const services::EchoChannelRouting& routing, const services::EchoErrorPolicy& echoErrorPolicy, Args&&... sesameSecuredArgs)
            : sesameSecured(std::forward<Args>(sesameSecuredArgs)...)
            , echo(sesameSecured.secured, redSerializerFactory, blueSerializerFactory, routing, echoErrorPolicy)
        {
        }

        void Reset()
        {
            echo.Reset();
        }

        template<std::size_t MessageSize, uint8_t SplitBuffers = 2>
        struct WithMessageSize;

        SesameInstantiationSecured sesameSecured;
        services::EchoOnSesame echo;
    };

    struct EchoOnSesameSecuredSymmetricKey
        : EchoOnSesameSecured
    {
        template<class... Args>
        EchoOnSesameSecuredSymmetricKey(hal::SynchronousRandomDataGenerator& randomDataGenerator, services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory, const services::EchoChannelRouting& routing, const services::EchoErrorPolicy& echoErrorPolicy, Args&&... sesameSecuredArgs)
            : EchoOnSesameSecured(redSerializerFactory, blueSerializerFactory, routing, echoErrorPolicy, std::forward<Args>(sesameSecuredArgs)...)
            , policy(echo, echo, sesameSecured.secured, randomDataGenerator)
        {
        }

        template<std::size_t MessageSize, uint8_t SplitBuffers = 2>
        struct WithMessageSize;

        services::EchoPolicySymmetricKey policy;
    };

    template<std::size_t MessageSize, uint8_t SplitBuffers>
    struct EchoOnSesameSecuredSymmetricKey::WithMessageSize
        : private Sesame::Storage<MessageSize, SplitBuffers>
        , private services::SesameSecured::Storage<MessageSize>
        , public EchoOnSesameSecuredSymmetricKey
    {
        WithMessageSize(hal::SynchronousRandomDataGenerator& randomDataGenerator, services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory, const services::EchoChannelRouting& routing, const services::EchoErrorPolicy& echoErrorPolicy, services::AesGcmEncryptors& encryptors, hal::BufferedSerialCommunication& serialCommunication, const services::SesameSecured::KeyMaterial& keyMaterial = {}, services::SesameInitializer& initializer = services::immediatelyGranted)
            : EchoOnSesameSecuredSymmetricKey(randomDataGenerator, redSerializerFactory, blueSerializerFactory, routing, echoErrorPolicy, static_cast<Sesame::StorageBase&>(*this), static_cast<services::SesameSecured::StorageBase&>(*this), encryptors, serialCommunication, keyMaterial, initializer)
        {
        }

#ifdef EMIL_USE_MBEDTLS
        struct WithCryptoMbedTls;
#endif
    };

#ifdef EMIL_USE_MBEDTLS
    template<std::size_t MessageSize, uint8_t SplitBuffers>
    struct EchoOnSesameSecuredSymmetricKey::WithMessageSize<MessageSize, SplitBuffers>::WithCryptoMbedTls
        : private services::SesameSecuredMbedTlsEncryptors
        , public EchoOnSesameSecuredSymmetricKey::WithMessageSize<MessageSize, SplitBuffers>
    {
        WithCryptoMbedTls(hal::BufferedSerialCommunication& serialCommunication, services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory, const services::EchoChannelRouting& routing, const services::SesameSecured::KeyMaterial& keyMaterial,
            hal::SynchronousRandomDataGenerator& randomDataGenerator, const services::EchoErrorPolicy& echoErrorPolicy = services::echoErrorPolicyAbortOnMessageFormatError, services::SesameInitializer& initializer = services::immediatelyGranted)
            : EchoOnSesameSecuredSymmetricKey::WithMessageSize<MessageSize, SplitBuffers>(randomDataGenerator, redSerializerFactory, blueSerializerFactory, routing, echoErrorPolicy, static_cast<services::AesGcmEncryptors&>(*this), serialCommunication, keyMaterial, initializer)
        {}
    };
#endif

    struct EchoOnSesameSecuredDiffieHellman
        : EchoOnSesameSecured
    {
        template<class... Args>
        EchoOnSesameSecuredDiffieHellman(const services::EchoPolicyDiffieHellman::Crypto& crypto, services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory, const services::EchoChannelRouting& routing, const services::EchoErrorPolicy& echoErrorPolicy, Args&&... sesameSecuredArgs)
            : EchoOnSesameSecured(redSerializerFactory, blueSerializerFactory, routing, echoErrorPolicy, std::forward<Args>(sesameSecuredArgs)...)
            , policy(crypto, echo, echo, sesameSecured.secured)
        {
        }

        template<class CryptoType, std::size_t MessageSize, uint8_t SplitBuffers = 2>
        struct WithCryptoAndMessageSize;

        services::EchoPolicyDiffieHellman policy;
    };

    template<class CryptoType, std::size_t MessageSize, uint8_t SplitBuffers>
    struct EchoOnSesameSecuredDiffieHellman::WithCryptoAndMessageSize
        : private CryptoType
        , private Sesame::Storage<MessageSize, SplitBuffers>
        , private services::SesameSecured::Storage<MessageSize>
        , public EchoOnSesameSecuredDiffieHellman
    {
        template<class... CryptoArgs>
        WithCryptoAndMessageSize(hal::BufferedSerialCommunication& serialCommunication, services::MethodSerializerFactory& redSerializerFactory, services::MethodSerializerFactory& blueSerializerFactory, const services::EchoChannelRouting& routing,
            const services::EchoErrorPolicy& echoErrorPolicy, services::SesameInitializer& initializer, CryptoArgs&&... cryptoArgs)
            : CryptoType(std::forward<CryptoArgs>(cryptoArgs)...)
            , EchoOnSesameSecuredDiffieHellman(static_cast<const services::EchoPolicyDiffieHellman::Crypto&>(*this), redSerializerFactory, blueSerializerFactory, routing, echoErrorPolicy,
                  static_cast<Sesame::StorageBase&>(*this), static_cast<services::SesameSecured::StorageBase&>(*this), static_cast<const services::EchoPolicyDiffieHellman::Crypto&>(*this).encryptors, serialCommunication, services::SesameSecured::KeyMaterial{}, initializer)
        {
        }
    };
}

#endif
