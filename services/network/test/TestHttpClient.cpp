#include "infra/event/test_helper/EventDispatcherWithWeakPtrFixture.hpp"
#include "infra/stream/StdStringOutputStream.hpp"
#include "infra/util/test_helper/MockCallback.hpp"
#include "services/network/Http.hpp"
#include "services/network/HttpClientImpl.hpp"
#include "services/network/test_doubles/ConnectionMock.hpp"
#include "services/network/test_doubles/ConnectionStub.hpp"
#include "services/network/test_doubles/HttpClientMock.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

TEST(HttpTest, parse_components_from_url)
{
    EXPECT_EQ("http", services::SchemeFromUrl(infra::BoundedConstString("http://host/path")));
    EXPECT_EQ("host", services::HostFromUrl(infra::BoundedConstString("http://host/path")));
    EXPECT_EQ("host", services::HostFromUrl(infra::BoundedConstString("http://host?query")));
    EXPECT_EQ("/path", services::PathFromUrl(infra::BoundedConstString("http://host/path")));
    EXPECT_EQ("?query", services::PathFromUrl(infra::BoundedConstString("http://host?query")));
    EXPECT_EQ("/path/more", services::PathFromUrl(infra::BoundedConstString("http://host/path/more")));
}

TEST(HttpTest, write_formatted_HttpHeader_to_stream)
{
    services::HttpHeader header{ "Key", "Value" };
    infra::StdStringOutputStream::WithStorage stream;

    stream << header;

    EXPECT_EQ("Key:Value", stream.Storage());
}

struct HttpStatusCodeWithString
{
    services::HttpStatusCode code;
    std::string string;
};

class HttpStatusMessageFormattingTest
    : public testing::TestWithParam<HttpStatusCodeWithString>
{
public:
    infra::StdStringOutputStream::WithStorage stream;
};

TEST_P(HttpStatusMessageFormattingTest, write_formatted_HttpStatusCode_to_stream)
{
    auto parameter = GetParam();
    stream << parameter.code;
    EXPECT_EQ(parameter.string, stream.Storage());
}

INSTANTIATE_TEST_SUITE_P(HttpStatusMessageTest, HttpStatusMessageFormattingTest,
    testing::Values(
        HttpStatusCodeWithString{ services::HttpStatusCode::Continue, "Continue" },
        HttpStatusCodeWithString{ services::HttpStatusCode::SwitchingProtocols, "SwitchingProtocols" },
        HttpStatusCodeWithString{ services::HttpStatusCode::OK, "OK" },
        HttpStatusCodeWithString{ services::HttpStatusCode::Created, "Created" },
        HttpStatusCodeWithString{ services::HttpStatusCode::Accepted, "Accepted" },
        HttpStatusCodeWithString{ services::HttpStatusCode::NonAuthorativeInformation, "NonAuthorativeInformation" },
        HttpStatusCodeWithString{ services::HttpStatusCode::NoContent, "NoContent" },
        HttpStatusCodeWithString{ services::HttpStatusCode::ResetContent, "ResetContent" },
        HttpStatusCodeWithString{ services::HttpStatusCode::PartialContent, "PartialContent" },
        HttpStatusCodeWithString{ services::HttpStatusCode::MultipleChoices, "MultipleChoices" },
        HttpStatusCodeWithString{ services::HttpStatusCode::MovedPermanently, "MovedPermanently" },
        HttpStatusCodeWithString{ services::HttpStatusCode::Found, "Found" },
        HttpStatusCodeWithString{ services::HttpStatusCode::SeeOther, "SeeOther" },
        HttpStatusCodeWithString{ services::HttpStatusCode::NotModified, "NotModified" },
        HttpStatusCodeWithString{ services::HttpStatusCode::UseProxy, "UseProxy" },
        HttpStatusCodeWithString{ services::HttpStatusCode::TemporaryRedirect, "TemporaryRedirect" },
        HttpStatusCodeWithString{ services::HttpStatusCode::PermanentRedirect, "PermanentRedirect" },
        HttpStatusCodeWithString{ services::HttpStatusCode::BadRequest, "BadRequest" },
        HttpStatusCodeWithString{ services::HttpStatusCode::Unauthorized, "Unauthorized" },
        HttpStatusCodeWithString{ services::HttpStatusCode::PaymentRequired, "PaymentRequired" },
        HttpStatusCodeWithString{ services::HttpStatusCode::Forbidden, "Forbidden" },
        HttpStatusCodeWithString{ services::HttpStatusCode::NotFound, "NotFound" },
        HttpStatusCodeWithString{ services::HttpStatusCode::MethodNotAllowed, "MethodNotAllowed" },
        HttpStatusCodeWithString{ services::HttpStatusCode::NotAcceptable, "NotAcceptable" },
        HttpStatusCodeWithString{ services::HttpStatusCode::ProxyAuthenticationRequired, "ProxyAuthenticationRequired" },
        HttpStatusCodeWithString{ services::HttpStatusCode::RequestTimeOut, "RequestTimeOut" },
        HttpStatusCodeWithString{ services::HttpStatusCode::Conflict, "Conflict" },
        HttpStatusCodeWithString{ services::HttpStatusCode::Gone, "Gone" },
        HttpStatusCodeWithString{ services::HttpStatusCode::LengthRequired, "LengthRequired" },
        HttpStatusCodeWithString{ services::HttpStatusCode::PreconditionFailed, "PreconditionFailed" },
        HttpStatusCodeWithString{ services::HttpStatusCode::RequestEntityTooLarge, "RequestEntityTooLarge" },
        HttpStatusCodeWithString{ services::HttpStatusCode::RequestUriTooLarge, "RequestUriTooLarge" },
        HttpStatusCodeWithString{ services::HttpStatusCode::UnsupportedMediaType, "UnsupportedMediaType" },
        HttpStatusCodeWithString{ services::HttpStatusCode::RequestRangeNotSatisfiable, "RequestRangeNotSatisfiable" },
        HttpStatusCodeWithString{ services::HttpStatusCode::ExpectationFailed, "ExpectationFailed" },
        HttpStatusCodeWithString{ services::HttpStatusCode::MisdirectedRequest, "MisdirectedRequest" },
        HttpStatusCodeWithString{ services::HttpStatusCode::UnprocessableContent, "UnprocessableContent" },
        HttpStatusCodeWithString{ services::HttpStatusCode::Locked, "Locked" },
        HttpStatusCodeWithString{ services::HttpStatusCode::FailedDependency, "FailedDependency" },
        HttpStatusCodeWithString{ services::HttpStatusCode::TooEarly, "TooEarly" },
        HttpStatusCodeWithString{ services::HttpStatusCode::UpgradeRequired, "UpgradeRequired" },
        HttpStatusCodeWithString{ services::HttpStatusCode::PreconditionRequired, "PreconditionRequired" },
        HttpStatusCodeWithString{ services::HttpStatusCode::TooManyRequests, "TooManyRequests" },
        HttpStatusCodeWithString{ services::HttpStatusCode::RequestHeaderFieldsTooLarge, "RequestHeaderFieldsTooLarge" },
        HttpStatusCodeWithString{ services::HttpStatusCode::UnavailableForLegalReasons, "UnavailableForLegalReasons" },
        HttpStatusCodeWithString{ services::HttpStatusCode::InternalServerError, "InternalServerError" },
        HttpStatusCodeWithString{ services::HttpStatusCode::NotImplemented, "NotImplemented" },
        HttpStatusCodeWithString{ services::HttpStatusCode::BadGateway, "BadGateway" },
        HttpStatusCodeWithString{ services::HttpStatusCode::ServiceUnavailable, "ServiceUnavailable" },
        HttpStatusCodeWithString{ services::HttpStatusCode::GatewayTimeOut, "GatewayTimeOut" },
        HttpStatusCodeWithString{ services::HttpStatusCode::HttpVersionNotSupported, "HttpVersionNotSupported" },
        HttpStatusCodeWithString{ services::HttpStatusCode::VariantAlsoNegotiates, "VariantAlsoNegotiates" },
        HttpStatusCodeWithString{ services::HttpStatusCode::InsufficientStorage, "InsufficientStorage" },
        HttpStatusCodeWithString{ services::HttpStatusCode::LoopDetected, "LoopDetected" },
        HttpStatusCodeWithString{ services::HttpStatusCode::NotExtended, "NotExtended" },
        HttpStatusCodeWithString{ services::HttpStatusCode::NetworkAuthenticationRequired, "NetworkAuthenticationRequired" },
        HttpStatusCodeWithString{ static_cast<services::HttpStatusCode>(900), "Unknown HTTP status: 900" }));

struct HttpStatusCodeAndString
{
    std::string string;
    services::HttpStatusCode code;
};

class HttpStatusMessageParsingTest
    : public testing::TestWithParam<HttpStatusCodeAndString>
{
public:
    infra::StdStringOutputStream::WithStorage stream;
};

TEST_P(HttpStatusMessageParsingTest, read_formatted_HttpStatusCode_from_string)
{
    const auto parameter = GetParam();
    EXPECT_THAT(services::HttpStatusCodeFromString(parameter.string), testing::Eq(parameter.code));
}

INSTANTIATE_TEST_SUITE_P(HttpStatusMessageTest, HttpStatusMessageParsingTest,
    testing::Values(
        HttpStatusCodeAndString{ "100", services::HttpStatusCode::Continue },
        HttpStatusCodeAndString{ "101", services::HttpStatusCode::SwitchingProtocols },
        HttpStatusCodeAndString{ "200", services::HttpStatusCode::OK },
        HttpStatusCodeAndString{ "201", services::HttpStatusCode::Created },
        HttpStatusCodeAndString{ "202", services::HttpStatusCode::Accepted },
        HttpStatusCodeAndString{ "203", services::HttpStatusCode::NonAuthorativeInformation },
        HttpStatusCodeAndString{ "204", services::HttpStatusCode::NoContent },
        HttpStatusCodeAndString{ "205", services::HttpStatusCode::ResetContent },
        HttpStatusCodeAndString{ "206", services::HttpStatusCode::PartialContent },
        HttpStatusCodeAndString{ "300", services::HttpStatusCode::MultipleChoices },
        HttpStatusCodeAndString{ "301", services::HttpStatusCode::MovedPermanently },
        HttpStatusCodeAndString{ "302", services::HttpStatusCode::Found },
        HttpStatusCodeAndString{ "303", services::HttpStatusCode::SeeOther },
        HttpStatusCodeAndString{ "304", services::HttpStatusCode::NotModified },
        HttpStatusCodeAndString{ "305", services::HttpStatusCode::UseProxy },
        HttpStatusCodeAndString{ "307", services::HttpStatusCode::TemporaryRedirect },
        HttpStatusCodeAndString{ "308", services::HttpStatusCode::PermanentRedirect },
        HttpStatusCodeAndString{ "400", services::HttpStatusCode::BadRequest },
        HttpStatusCodeAndString{ "401", services::HttpStatusCode::Unauthorized },
        HttpStatusCodeAndString{ "402", services::HttpStatusCode::PaymentRequired },
        HttpStatusCodeAndString{ "403", services::HttpStatusCode::Forbidden },
        HttpStatusCodeAndString{ "404", services::HttpStatusCode::NotFound },
        HttpStatusCodeAndString{ "405", services::HttpStatusCode::MethodNotAllowed },
        HttpStatusCodeAndString{ "406", services::HttpStatusCode::NotAcceptable },
        HttpStatusCodeAndString{ "407", services::HttpStatusCode::ProxyAuthenticationRequired },
        HttpStatusCodeAndString{ "408", services::HttpStatusCode::RequestTimeOut },
        HttpStatusCodeAndString{ "409", services::HttpStatusCode::Conflict },
        HttpStatusCodeAndString{ "410", services::HttpStatusCode::Gone },
        HttpStatusCodeAndString{ "411", services::HttpStatusCode::LengthRequired },
        HttpStatusCodeAndString{ "412", services::HttpStatusCode::PreconditionFailed },
        HttpStatusCodeAndString{ "413", services::HttpStatusCode::RequestEntityTooLarge },
        HttpStatusCodeAndString{ "414", services::HttpStatusCode::RequestUriTooLarge },
        HttpStatusCodeAndString{ "415", services::HttpStatusCode::UnsupportedMediaType },
        HttpStatusCodeAndString{ "416", services::HttpStatusCode::RequestRangeNotSatisfiable },
        HttpStatusCodeAndString{ "417", services::HttpStatusCode::ExpectationFailed },
        HttpStatusCodeAndString{ "421", services::HttpStatusCode::MisdirectedRequest },
        HttpStatusCodeAndString{ "422", services::HttpStatusCode::UnprocessableContent },
        HttpStatusCodeAndString{ "423", services::HttpStatusCode::Locked },
        HttpStatusCodeAndString{ "424", services::HttpStatusCode::FailedDependency },
        HttpStatusCodeAndString{ "425", services::HttpStatusCode::TooEarly },
        HttpStatusCodeAndString{ "426", services::HttpStatusCode::UpgradeRequired },
        HttpStatusCodeAndString{ "428", services::HttpStatusCode::PreconditionRequired },
        HttpStatusCodeAndString{ "429", services::HttpStatusCode::TooManyRequests },
        HttpStatusCodeAndString{ "431", services::HttpStatusCode::RequestHeaderFieldsTooLarge },
        HttpStatusCodeAndString{ "451", services::HttpStatusCode::UnavailableForLegalReasons },
        HttpStatusCodeAndString{ "500", services::HttpStatusCode::InternalServerError },
        HttpStatusCodeAndString{ "501", services::HttpStatusCode::NotImplemented },
        HttpStatusCodeAndString{ "502", services::HttpStatusCode::BadGateway },
        HttpStatusCodeAndString{ "503", services::HttpStatusCode::ServiceUnavailable },
        HttpStatusCodeAndString{ "504", services::HttpStatusCode::GatewayTimeOut },
        HttpStatusCodeAndString{ "505", services::HttpStatusCode::HttpVersionNotSupported },
        HttpStatusCodeAndString{ "506", services::HttpStatusCode::VariantAlsoNegotiates },
        HttpStatusCodeAndString{ "507", services::HttpStatusCode::InsufficientStorage },
        HttpStatusCodeAndString{ "508", services::HttpStatusCode::LoopDetected },
        HttpStatusCodeAndString{ "510", services::HttpStatusCode::NotExtended },
        HttpStatusCodeAndString{ "511", services::HttpStatusCode::NetworkAuthenticationRequired }));

class HttpClientTest
    : public testing::Test
    , public infra::EventDispatcherWithWeakPtrFixture
{
public:
    HttpClientTest()
    {
        EXPECT_CALL(factory, Hostname()).WillRepeatedly(testing::Return("localhost"));
        EXPECT_CALL(factory, Port()).WillRepeatedly(testing::Return(80));
        EXPECT_CALL(factory2, Hostname()).WillRepeatedly(testing::Return("localhost"));
        EXPECT_CALL(factory2, Port()).WillRepeatedly(testing::Return(80));
        EXPECT_CALL(connectionFactory, Connect(testing::Ref(connector)));
        connector.Connect(factory);
    }

    ~HttpClientTest() override
    {
        EXPECT_CALL(client, Detaching()).Times(testing::AnyNumber());
    }

    void Connect()
    {
        EXPECT_CALL(factory, ConnectionEstablished(testing::_)).WillOnce(testing::Invoke([this](infra::AutoResetFunction<void(infra::SharedPtr<services::HttpClientObserver> client)>&& createdClient)
            {
                EXPECT_CALL(client, Attached());
                createdClient(clientPtr);
            }));

        connector.ConnectionEstablished([this](infra::SharedPtr<services::ConnectionObserver> connectionObserver)
            {
                connection.Attach(connectionObserver);
            });
    }

    testing::StrictMock<services::HttpClientObserverMock> client;
    testing::StrictMock<services::ConnectionFactoryWithNameResolverMock> connectionFactory;
    testing::StrictMock<services::HttpClientObserverFactoryMock> factory;
    testing::StrictMock<services::HttpClientObserverFactoryMock> factory2;
    services::HttpClientConnectorWithNameResolverImpl<> connector{ connectionFactory };
    testing::StrictMock<services::ConnectionStubWithAckReceivedMock> connection;
    infra::SharedPtr<services::Connection> connectionPtr{ infra::UnOwnedSharedPtr(connection) };
    infra::SharedPtr<services::HttpClientObserver> clientPtr{ infra::UnOwnedSharedPtr(client) };
};

TEST_F(HttpClientTest, refused_connection_propagates_to_HttpClientFactory)
{
    EXPECT_CALL(factory, ConnectionFailed(services::HttpClientObserverFactory::ConnectFailReason::refused));
    connector.ConnectionFailed(services::ClientConnectionObserverFactoryWithNameResolver::ConnectFailReason::refused);
}

TEST_F(HttpClientTest, connection_failed_propagates_to_HttpClientFactory)
{
    EXPECT_CALL(factory, ConnectionFailed(services::HttpClientObserverFactory::ConnectFailReason::connectionAllocationFailed));
    connector.ConnectionFailed(services::ClientConnectionObserverFactoryWithNameResolver::ConnectFailReason::connectionAllocationFailed);
}

TEST_F(HttpClientTest, second_connection_is_tried_when_first_is_refused)
{
    connector.Connect(factory2);

    EXPECT_CALL(factory, ConnectionFailed(services::HttpClientObserverFactory::ConnectFailReason::refused));
    EXPECT_CALL(connectionFactory, Connect(testing::Ref(connector)));
    connector.ConnectionFailed(services::ClientConnectionObserverFactoryWithNameResolver::ConnectFailReason::refused);
}

TEST_F(HttpClientTest, second_connection_is_tried_when_first_is_cancelled)
{
    connector.Connect(factory2);

    EXPECT_CALL(connectionFactory, CancelConnect(testing::Ref(connector)));
    EXPECT_CALL(connectionFactory, Connect(testing::Ref(connector)));
    connector.CancelConnect(factory);
}

TEST_F(HttpClientTest, second_connection_is_removed_on_CancelConnect)
{
    connector.Connect(factory2);
    connector.CancelConnect(factory2);

    EXPECT_CALL(factory, ConnectionFailed(services::HttpClientObserverFactory::ConnectFailReason::connectionAllocationFailed));
    connector.ConnectionFailed(services::ClientConnectionObserverFactoryWithNameResolver::ConnectFailReason::connectionAllocationFailed);
}

TEST_F(HttpClientTest, second_connection_is_tried_when_first_is_closed)
{
    connector.Connect(factory2);

    Connect();
    EXPECT_CALL(connection, AbortAndDestroyMock());
    EXPECT_CALL(client, Detaching());
    EXPECT_CALL(connectionFactory, Connect(testing::Ref(connector)));
    connection.AbortAndDestroy();
}

TEST_F(HttpClientTest, closed_connection_results_in_ClosingConnection)
{
    Connect();

    EXPECT_CALL(connection, AbortAndDestroyMock());
    EXPECT_CALL(client, Detaching());
    connection.AbortAndDestroy();
}

TEST_F(HttpClientTest, Close_propagates_to_Connection)
{
    Connect();

    EXPECT_CALL(connection, CloseAndDestroyMock());
    EXPECT_CALL(client, Detaching());
    client.Subject().CloseConnection();
}

TEST_F(HttpClientTest, AckReceived_propagates_to_Connection)
{
    Connect();

    EXPECT_CALL(connection, AckReceivedMock());
    client.Subject().AckReceived();
}

TEST_F(HttpClientTest, after_ConnectionEstablished_HttpClient_is_connected)
{
    EXPECT_CALL(factory, ConnectionEstablished(testing::_)).WillOnce(testing::Invoke([this](infra::AutoResetFunction<void(infra::SharedPtr<services::HttpClientObserver> client)>&& createdClient)
        {
            EXPECT_CALL(client, Attached());
            createdClient(clientPtr);
        }));

    connector.ConnectionEstablished([this](infra::SharedPtr<services::ConnectionObserver> connectionObserver)
        {
            connection.Attach(connectionObserver);
        });
}

TEST_F(HttpClientTest, Get_request_is_executed)
{
    Connect();
    client.Subject().Get("/api/thing");

    ExecuteAllActions();

    EXPECT_EQ("GET /api/thing HTTP/1.1\r\nHost:localhost\r\n\r\n", connection.SentDataAsString());
}

TEST_F(HttpClientTest, host_header_is_unaffected_by_overwrite_of_factory_hostname_storage)
{
    std::array<char, 9> hostnameStorage{ 'l', 'o', 'c', 'a', 'l', 'h', 'o', 's', 't' };
    EXPECT_CALL(factory, Hostname()).WillRepeatedly(testing::Return(infra::BoundedConstString(hostnameStorage.data(), hostnameStorage.size())));

    Connect();
    hostnameStorage.fill(static_cast<char>(0xBE));
    client.Subject().Get("/api/thing");

    ExecuteAllActions();

    EXPECT_THAT(connection.SentDataAsString(), testing::Eq("GET /api/thing HTTP/1.1\r\nHost:localhost\r\n\r\n"));
}

TEST_F(HttpClientTest, hostname_of_253_bytes_is_sent_unchanged)
{
    constexpr std::size_t maxHostnameSize = 253;
    const std::string hostname(maxHostnameSize, 'h');
    EXPECT_CALL(factory, Hostname()).WillRepeatedly(testing::Return(infra::BoundedConstString(hostname.data(), hostname.size())));

    Connect();
    client.Subject().Get("/api/thing");

    ExecuteAllActions();

    EXPECT_THAT(connection.SentDataAsString(), testing::Eq("GET /api/thing HTTP/1.1\r\nHost:" + hostname + "\r\n\r\n"));
}

TEST_F(HttpClientTest, Get_request_is_executed_with_empty_path)
{
    Connect();
    client.Subject().Get("/");

    ExecuteAllActions();

    EXPECT_EQ("GET / HTTP/1.1\r\nHost:localhost\r\n\r\n", connection.SentDataAsString());
}

TEST_F(HttpClientTest, Head_request_is_executed)
{
    Connect();
    client.Subject().Head("/api/thing");

    ExecuteAllActions();

    EXPECT_EQ("HEAD /api/thing HTTP/1.1\r\nHost:localhost\r\n\r\n", connection.SentDataAsString());
}

TEST_F(HttpClientTest, Connect_request_is_executed)
{
    Connect();
    client.Subject().Connect("/api/thing");

    ExecuteAllActions();
    EXPECT_EQ("CONNECT /api/thing HTTP/1.1\r\nHost:localhost\r\n\r\n", connection.SentDataAsString());
}

TEST_F(HttpClientTest, Options_request_is_executed)
{
    Connect();
    client.Subject().Options("/api/thing");

    ExecuteAllActions();
    EXPECT_EQ("OPTIONS /api/thing HTTP/1.1\r\nHost:localhost\r\n\r\n", connection.SentDataAsString());
}

TEST_F(HttpClientTest, Post_request_is_executed)
{
    Connect();
    client.Subject().Post("/api/thing", "body contents");

    ExecuteAllActions();
    EXPECT_EQ("POST /api/thing HTTP/1.1\r\nHost:localhost\r\nContent-Length:13\r\n\r\nbody contents", connection.SentDataAsString());
}

TEST_F(HttpClientTest, Put_request_is_executed)
{
    Connect();
    client.Subject().Put("/api/thing", "body contents");

    ExecuteAllActions();
    EXPECT_EQ("PUT /api/thing HTTP/1.1\r\nHost:localhost\r\nContent-Length:13\r\n\r\nbody contents", connection.SentDataAsString());
}

TEST_F(HttpClientTest, large_Put_request_is_executed)
{
    connection.maxSendStreamSize = 100;

    Connect();
    client.Subject().Put("/api/thing", "01234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789");

    ExecuteAllActions();
    EXPECT_EQ("PUT /api/thing HTTP/1.1\r\nHost:localhost\r\nContent-Length:200\r\n\r\n01234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789", connection.SentDataAsString());
}

TEST_F(HttpClientTest, header_larger_than_send_stream_is_split_across_multiple_send_streams)
{
    connection.maxSendStreamSize = 20;

    Connect();
    client.Subject().Get("/api/thing");

    ExecuteAllActions();
    EXPECT_EQ("GET /api/thing HTTP/1.1\r\nHost:localhost\r\n\r\n", connection.SentDataAsString());
}

TEST_F(HttpClientTest, request_with_headers_larger_than_send_stream_is_executed)
{
    connection.maxSendStreamSize = 20;

    Connect();
    std::array<services::HttpHeader, 2> headers{ services::HttpHeader{ "Authorization", "Basic Y29ubmVjdGl2aXR5OmlzY29vbA==" }, { "Connection", "close" } };

    client.Subject().Get("/api/thing", headers);

    ExecuteAllActions();
    EXPECT_EQ("GET /api/thing HTTP/1.1\r\nAuthorization:Basic Y29ubmVjdGl2aXR5OmlzY29vbA==\r\nConnection:close\r\nHost:localhost\r\n\r\n", connection.SentDataAsString());
}

TEST_F(HttpClientTest, Patch_request_is_executed)
{
    Connect();
    client.Subject().Patch("/api/thing", "body contents");

    ExecuteAllActions();
    EXPECT_EQ("PATCH /api/thing HTTP/1.1\r\nHost:localhost\r\nContent-Length:13\r\n\r\nbody contents", connection.SentDataAsString());
}

TEST_F(HttpClientTest, Delete_request_is_executed)
{
    Connect();
    client.Subject().Delete("/api/thing", {});

    ExecuteAllActions();
    EXPECT_EQ("DELETE /api/thing HTTP/1.1\r\nHost:localhost\r\n\r\n", connection.SentDataAsString());
}

TEST_F(HttpClientTest, request_contains_correct_headers)
{
    Connect();
    std::array<services::HttpHeader, 2> headers{ services::HttpHeader{ "Authorization", "Basic Y29ubmVjdGl2aXR5OmlzY29vbA==" }, { "Connection", "close" } };

    client.Subject().Get("/api/thing", headers);

    ExecuteAllActions();
    EXPECT_EQ("GET /api/thing HTTP/1.1\r\nAuthorization:Basic Y29ubmVjdGl2aXR5OmlzY29vbA==\r\nConnection:close\r\nHost:localhost\r\n\r\n", connection.SentDataAsString());
}

TEST_F(HttpClientTest, incorrect_response_version_should_not_call_StatusAvailable)
{
    Connect();

    EXPECT_CALL(client, StatusAvailable(testing::_)).Times(0);

    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(connection, AbortAndDestroyMock());
    EXPECT_CALL(client, Detaching());
    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/X.Y 200 Success\r\n")));
}

TEST_F(HttpClientTest, unexpected_response_code_should_call_StatusAvailable)
{
    Connect();

    EXPECT_CALL(client, StatusAvailable(static_cast<services::HttpStatusCode>(900)));

    EXPECT_CALL(connection, AckReceivedMock());
    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 900 Invalid\r\n")));
}

TEST_F(HttpClientTest, response_with_supported_http_version_should_call_StatusAvailable)
{
    Connect();

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());
    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n")));

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());
    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\nContent-Length:0\r\n\r\n")));
}

TEST_F(HttpClientTest, ResponseAvailable_contains_correct_status_code)
{
    Connect();

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::Continue));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());
    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 100 Continue\r\nContent-Length:0\r\n\r\n")));

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());
    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\nContent-Length:0\r\n\r\n")));

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::BadRequest));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());
    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 400 Bad Request\r\nContent-Length:0\r\n\r\n")));
}

TEST_F(HttpClientTest, ResponseAvailable_contains_response_headers)
{
    Connect();

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Date", "Sat, 28 Nov 2009 04:36:25 GMT")));
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Expires", "-1")));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());

    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\nDate:Sat, 28 Nov 2009 04:36:25 GMT\r\nExpires:-1\r\nContent-Length:0\r\n\r\n")));
}

TEST_F(HttpClientTest, too_long_header_is_rejected)
{
    Connect();

    EXPECT_CALL(client, StatusAvailable(testing::_));

    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(connection, AbortAndDestroyMock());
    EXPECT_CALL(client, Detaching());
    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.0 200 Success\r\n012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789\r\n")));
}

TEST_F(HttpClientTest, leading_spaces_are_stripped_from_header)
{
    Connect();

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Header", "Header Data")));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());

    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\nHeader:  Header Data\r\nContent-Length:0\r\n\r\n")));
}

TEST_F(HttpClientTest, handle_headers_without_content)
{
    Connect();

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Header", "")));
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("AnotherHeader", "")));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());

    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\nHeader:  \r\nAnotherHeader:\r\nContent-Length:0\r\n\r\n")));
}

TEST_F(HttpClientTest, ResponseAvailable_forwards_response_body_to_client)
{
    Connect();

    EXPECT_CALL(connection, AckReceivedMock()).Times(2);
    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Date", "Sat, 28 Nov 2009 04:36:25 GMT")));
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Expires", "-1")));
    EXPECT_CALL(client, BodyAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
        {
            infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
            EXPECT_EQ("body\r\ndata", infra::ByteRangeAsString(stream.ContiguousRange()));
        }));
    EXPECT_CALL(client, BodyComplete());

    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\nDate:Sat, 28 Nov 2009 04:36:25 GMT\r\nExpires:-1\r\nContent-Length:10\r\n\r\nbody\r\ndata")));
}

TEST_F(HttpClientTest, ResponseAvailable_with_lower_case_headers_forwards_response_body_to_client)
{
    Connect();

    EXPECT_CALL(connection, AckReceivedMock()).Times(2);
    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(client, BodyAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
        {
            infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
            EXPECT_EQ("body\r\ndata", infra::ByteRangeAsString(stream.ContiguousRange()));
        }));
    EXPECT_CALL(client, BodyComplete());

    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\ncontent-length:10\r\n\r\nbody\r\ndata")));
}

TEST_F(HttpClientTest, ResponseAvailable_without_ContentLength_is_rejected)
{
    Connect();

    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(connection, AbortAndDestroyMock());
    EXPECT_CALL(client, Detaching());

    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\n\r\nbody\r\ndata")));
}

TEST_F(HttpClientTest, response_in_parts_is_handled)
{
    Connect();

    client.Subject().Get("/");
    ExecuteAllActions();

    EXPECT_CALL(connection, AckReceivedMock()).Times(6);
    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\n")));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("Date:Sat, 28 Nov 2009 04:36:25 GMT\r")));
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Date", "Sat, 28 Nov 2009 04:36:25 GMT")));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("\n")));

    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Expires", "-1")));
    EXPECT_CALL(client, BodyAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
        {
            infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
            EXPECT_EQ("body\r\ndat", infra::ByteRangeAsString(stream.ContiguousRange()));
        }));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("Expires:-1\r\nContent-Length:10\r\n\r\nbody\r\ndat")));

    EXPECT_CALL(client, BodyAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
        {
            infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
            EXPECT_EQ("a", infra::ByteRangeAsString(stream.ContiguousRange()));
        }));
    EXPECT_CALL(client, BodyComplete());
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("a")));
}

TEST_F(HttpClientTest, data_up_to_ContentLength_is_handled)
{
    Connect();

    client.Subject().Get("/");
    ExecuteAllActions();

    EXPECT_CALL(connection, AckReceivedMock()).Times(3);
    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Date", "Sat, 28 Nov 2009 04:36:25 GMT")));
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Expires", "-1")));
    EXPECT_CALL(client, BodyAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
        {
            infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
            EXPECT_EQ("body\r\nda", infra::ByteRangeAsString(stream.ContiguousRange()));
        }));
    EXPECT_CALL(client, BodyComplete());

    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\n")));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("Date:Sat, 28 Nov 2009 04:36:25 GMT\r\nExpires:-1\r\nContent-Length:8\r\n\r\nbody\r\ndata")));
}

TEST_F(HttpClientTest, data_in_excess_of_ContentLength_is_ignored)
{
    Connect();

    EXPECT_CALL(connection, AckReceivedMock()).Times(2);
    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Date", "Sat, 28 Nov 2009 04:36:25 GMT")));
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Expires", "-1")));
    EXPECT_CALL(client, BodyAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
        {
            infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
            EXPECT_EQ("body\r\ndata", infra::ByteRangeAsString(stream.ContiguousRange()));
        }));
    EXPECT_CALL(client, BodyComplete());

    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\nDate:Sat, 28 Nov 2009 04:36:25 GMT\r\nExpires:-1\r\nContent-Length:10\r\n\r\nbody\r\ndata")));

    EXPECT_CALL(connection, AbortAndDestroyMock());
    EXPECT_CALL(client, Detaching());
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("extradata")));
}

TEST_F(HttpClientTest, Close_while_StatusAvailable_is_handled)
{
    Connect();

    client.Subject().Get("/");
    ExecuteAllActions();

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK)).WillOnce(testing::Invoke([this](services::HttpStatusCode result)
        {
            EXPECT_CALL(connection, CloseAndDestroyMock());
            EXPECT_CALL(client, Detaching());
            client.Subject().CloseConnection();
        }));

    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\n")));
}

TEST_F(HttpClientTest, Close_while_HeaderAvailable_is_handled)
{
    Connect();

    client.Subject().Get("/");
    ExecuteAllActions();

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(client, HeaderAvailable(testing::_)).WillOnce(testing::Invoke([this](services::HttpHeader header)
        {
            ASSERT_EQ("header", header.Field());
            ASSERT_EQ("a", header.Value());
            EXPECT_CALL(connection, CloseAndDestroyMock());
            EXPECT_CALL(client, Detaching());
            client.Subject().CloseConnection();
        }));

    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\nheader: a\r\nheader: b\r\n")));
}

TEST_F(HttpClientTest, Close_while_BodyAvailable_is_handled)
{
    Connect();

    client.Subject().Get("/");
    ExecuteAllActions();

    EXPECT_CALL(connection, AckReceivedMock()).Times(3);
    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(client, BodyAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
        {
            reader = nullptr;
            EXPECT_CALL(connection, CloseAndDestroyMock());
            EXPECT_CALL(client, Detaching());
            client.Subject().CloseConnection();
        }));

    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\n")));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("Content-Length:8\r\n\r\nbody\r\ndata")));
}

TEST_F(HttpClientTest, when_reader_is_stored_body_available_sends_same_pointer)
{
    Connect();

    client.Subject().Get("/");
    ExecuteAllActions();

    EXPECT_CALL(connection, AckReceivedMock()).Times(5);
    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\n")));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("Date:Sat, 28 Nov 2009 04:36:25 GMT\r")));
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Date", "Sat, 28 Nov 2009 04:36:25 GMT")));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("\n")));

    infra::SharedPtr<infra::StreamReader> readerPtr;
    EXPECT_CALL(client, HeaderAvailable(services::HttpHeader("Expires", "-1")));
    EXPECT_CALL(client, BodyAvailable(testing::_)).WillOnce(testing::Invoke([this, &readerPtr](infra::SharedPtr<infra::StreamReader>&& reader)
        {
            readerPtr = reader;
            infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
            EXPECT_EQ("body\r\ndat", infra::ByteRangeAsString(stream.ContiguousRange()));
        }));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("Expires:-1\r\nContent-Length:10\r\n\r\nbody\r\ndat")));

    EXPECT_CALL(client, BodyAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
        {
            infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
            EXPECT_EQ("a", infra::ByteRangeAsString(stream.ContiguousRange()));
        }));
    EXPECT_CALL(client, BodyComplete());
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("a")));
}

TEST_F(HttpClientTest, closed_before_reader_is_reset)
{
    Connect();

    client.Subject().Get("/");
    ExecuteAllActions();

    auto clientConnection = connection.ObserverPtr(); // Keep the client alive so that reader may be kept alive a little longer

    EXPECT_CALL(connection, AckReceivedMock()).Times(2);
    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(client, BodyAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
        {
            EXPECT_CALL(connection, CloseAndDestroyMock());
            EXPECT_CALL(client, Detaching());
            client.Subject().CloseConnection();
            reader = nullptr;
        }));

    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\n")));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("Content-Length:8\r\n\r\nbody\r\ndata")));
}

TEST_F(HttpClientTest, Put_request_with_large_body_is_executed)
{
    Connect();
    client.Subject().Put("/api/thing");

    EXPECT_CALL(client, SendStreamAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamWriter>&& writer)
        {
            infra::TextOutputStream::WithErrorPolicy stream(*writer);
            stream << "data";

            EXPECT_CALL(client, SendStreamAvailable(testing::_));
        }));
    ExecuteAllActions();

    EXPECT_EQ("PUT /api/thing HTTP/1.1\r\nHost:localhost\r\nTransfer-Encoding:chunked\r\n\r\n4\r\ndata\r\n0\r\n\r\n", connection.SentDataAsString());

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());
    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n")));
}

TEST_F(HttpClientTest, Post_request_with_large_body_is_executed)
{
    Connect();
    client.Subject().Post("/api/thing");

    EXPECT_CALL(client, SendStreamAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamWriter>&& writer)
        {
            infra::TextOutputStream::WithErrorPolicy stream(*writer);
            stream << "data";

            EXPECT_CALL(client, SendStreamAvailable(testing::_));
        }));
    ExecuteAllActions();

    EXPECT_EQ("POST /api/thing HTTP/1.1\r\nHost:localhost\r\nTransfer-Encoding:chunked\r\n\r\n4\r\ndata\r\n0\r\n\r\n", connection.SentDataAsString());

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());
    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n")));
}

TEST_F(HttpClientTest, Put_request_with_content_size_is_executed)
{
    Connect();

    EXPECT_CALL(client, SendStreamAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamWriter>&& writer)
        {
            infra::TextOutputStream::WithErrorPolicy stream(*writer);
            stream << "data";
        }));

    client.Subject().Put("/api/thing", 4);
    ExecuteAllActions();

    EXPECT_EQ("PUT /api/thing HTTP/1.1\r\nHost:localhost\r\nContent-Length:4\r\n\r\ndata", connection.SentDataAsString());

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());
    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n")));
}

TEST_F(HttpClientTest, Put_request_with_content_size_using_partial_content)
{
    Connect();

    EXPECT_CALL(client, SendStreamAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamWriter>&& writer)
        {
            infra::TextOutputStream::WithErrorPolicy stream(*writer);
            stream << "da";
            EXPECT_CALL(client, SendStreamAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamWriter>&& writer)
                {
                    infra::TextOutputStream::WithErrorPolicy stream(*writer);
                    stream << "ta";
                }));
        }));

    client.Subject().Put("/api/thing", 4);
    ExecuteAllActions();

    EXPECT_EQ("PUT /api/thing HTTP/1.1\r\nHost:localhost\r\nContent-Length:4\r\n\r\ndata", connection.SentDataAsString());

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());
    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n")));
}

TEST_F(HttpClientTest, Post_request_with_content_size_is_executed)
{
    Connect();

    EXPECT_CALL(client, SendStreamAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamWriter>&& writer)
        {
            infra::TextOutputStream::WithErrorPolicy stream(*writer);
            stream << "data";
        }));

    client.Subject().Post("/api/thing", 4);
    ExecuteAllActions();

    EXPECT_EQ("POST /api/thing HTTP/1.1\r\nHost:localhost\r\nContent-Length:4\r\n\r\ndata", connection.SentDataAsString());

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());
    client.Subject().Get("/");
    ExecuteAllActions();
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n")));
}

TEST_F(HttpClientTest, chunked_transfer_is_delivered_in_parts)
{
    Connect();

    client.Subject().Get("/");
    ExecuteAllActions();

    EXPECT_CALL(connection, AckReceivedMock()).Times(9);
    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(client, BodyAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
                                                                {
                                                                    infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
                                                                    EXPECT_EQ("Wiki", infra::ByteRangeAsString(stream.ContiguousRange()));
                                                                }))
        .WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
            {
                infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
                EXPECT_EQ("pedia ", infra::ByteRangeAsString(stream.ContiguousRange()));
            }))
        .WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
            {
                infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
                EXPECT_EQ("in \r\n\r\nchunks.", infra::ByteRangeAsString(stream.ContiguousRange()));
            }));
    EXPECT_CALL(client, BodyComplete());

    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\n")));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("Transfer-Encoding:chunked\r\n\r\n4\r\nWiki\r\n6\r\npedia \r\nE\r\nin \r\n\r\nchunks.\r\n0\r\n\r\n")));
}

TEST_F(HttpClientTest, trailers_after_chunks_are_ignored)
{
    Connect();

    client.Subject().Get("/");
    ExecuteAllActions();

    EXPECT_CALL(connection, AckReceivedMock()).Times(9);
    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(client, BodyAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
                                                                {
                                                                    infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
                                                                    EXPECT_EQ("Wiki", infra::ByteRangeAsString(stream.ContiguousRange()));
                                                                }))
        .WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
            {
                infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
                EXPECT_EQ("pedia ", infra::ByteRangeAsString(stream.ContiguousRange()));
            }))
        .WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
            {
                infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
                EXPECT_EQ("in \r\n\r\nchunks.", infra::ByteRangeAsString(stream.ContiguousRange()));
            }));
    EXPECT_CALL(client, BodyComplete());

    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\n")));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("Transfer-Encoding:chunked\r\n\r\n4\r\nWiki\r\n6\r\npedia \r\nE\r\nin \r\n\r\nchunks.\r\n0\r\nContent-Encoding: text\r\n")));
}

TEST_F(HttpClientTest, chunk_extensions_are_ignored)
{
    Connect();

    client.Subject().Get("/");
    ExecuteAllActions();

    EXPECT_CALL(connection, AckReceivedMock()).Times(9);
    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(client, BodyAvailable(testing::_)).WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
                                                                {
                                                                    infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
                                                                    EXPECT_EQ("Wiki", infra::ByteRangeAsString(stream.ContiguousRange()));
                                                                }))
        .WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
            {
                infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
                EXPECT_EQ("pedia ", infra::ByteRangeAsString(stream.ContiguousRange()));
            }))
        .WillOnce(testing::Invoke([this](infra::SharedPtr<infra::StreamReader>&& reader)
            {
                infra::DataInputStream::WithErrorPolicy stream(*reader, infra::noFail);
                EXPECT_EQ("in \r\n\r\nchunks.", infra::ByteRangeAsString(stream.ContiguousRange()));
            }));
    EXPECT_CALL(client, BodyComplete());

    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.1 200 Success\r\n")));
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("Transfer-Encoding:chunked\r\n\r\n4;name=val\r\nWiki\r\n6\r\npedia \r\nE\r\nin \r\n\r\nchunks.\r\n0\r\n\r\n")));
}

TEST_F(HttpClientTest, Close_is_forwarded_to_observer)
{
    Connect();
    EXPECT_CALL(client, CloseRequested());
    connection.Observer().Close();
}

TEST_F(HttpClientTest, Close_results_in_CloseAndAbort_when_no_observer_is_attached)
{
    Connect();
    EXPECT_CALL(client, Detaching());
    client.Detach();
    EXPECT_CALL(connection, CloseAndDestroyMock());
    connection.Observer().Close();
}

TEST_F(HttpClientTest, Stop_while_closed)
{
    Connect();

    EXPECT_CALL(connection, CloseAndDestroyMock());
    EXPECT_CALL(client, Detaching());
    client.Subject().CloseConnection();

    infra::VerifyingFunction<void()> onDone;
    connector.Stop([&]()
        {
            onDone.callback();
        });
}

TEST_F(HttpClientTest, Stop_while_connection_open)
{
    Connect();

    infra::VerifyingFunction<void()> onDone;
    EXPECT_CALL(connection, CloseAndDestroyMock());
    EXPECT_CALL(client, Detaching());
    connector.Stop([&]()
        {
            onDone.callback();
        });
}

class HttpClientImplWithRedirectionTest
    : public testing::Test
    , public infra::EventDispatcherWithWeakPtrFixture
{
public:
    HttpClientImplWithRedirectionTest()
    {
        EXPECT_CALL(factory, Hostname()).WillRepeatedly(testing::Return("localhost"));
        EXPECT_CALL(factory, Port()).WillRepeatedly(testing::Return(80));
        EXPECT_CALL(connectionFactory, Connect(testing::Ref(connector)));
        connector.Connect(factory);
    }

    ~HttpClientImplWithRedirectionTest() override
    {
        EXPECT_CALL(client, Detaching()).Times(testing::AnyNumber());
    }

    void Connect()
    {
        EXPECT_CALL(factory, ConnectionEstablished(testing::_)).WillOnce(testing::Invoke([this](infra::AutoResetFunction<void(infra::SharedPtr<services::HttpClientObserver> client)>&& createdClient)
            {
                EXPECT_CALL(client, Attached());
                createdClient(clientPtr);
            }));

        connector.ConnectionEstablished([this](infra::SharedPtr<services::ConnectionObserver> connectionObserver)
            {
                connection.Attach(connectionObserver);
            });
    }

    void GetAndRedirect(infra::BoundedConstString redirection, infra::BoundedConstString hostname, uint16_t port)
    {
        Connect();
        client.Subject().Get("/api/thing");
        CheckContentAndRedirect("GET /api/thing HTTP/1.1\r\nHost:localhost\r\n\r\n", redirection, hostname, port);
    }

    void HeadAndRedirect(infra::BoundedConstString redirection, infra::BoundedConstString hostname, uint16_t port)
    {
        Connect();
        client.Subject().Head("/api/thing");
        CheckContentAndRedirect("HEAD /api/thing HTTP/1.1\r\nHost:localhost\r\n\r\n", redirection, hostname, port);
    }

    void ConnectAndRedirect(infra::BoundedConstString redirection, infra::BoundedConstString hostname, uint16_t port)
    {
        Connect();
        client.Subject().Connect("/api/thing");
        CheckContentAndRedirect("CONNECT /api/thing HTTP/1.1\r\nHost:localhost\r\n\r\n", redirection, hostname, port);
    }

    void OptionsAndRedirect(infra::BoundedConstString redirection, infra::BoundedConstString hostname, uint16_t port)
    {
        Connect();
        client.Subject().Options("/api/thing");
        CheckContentAndRedirect("OPTIONS /api/thing HTTP/1.1\r\nHost:localhost\r\n\r\n", redirection, hostname, port);
    }

    void PostAndRedirect(infra::BoundedConstString redirection, infra::BoundedConstString hostname, uint16_t port)
    {
        Connect();
        client.Subject().Post("/api/thing", "content");
        CheckContentAndRedirect("POST /api/thing HTTP/1.1\r\nHost:localhost\r\nContent-Length:7\r\n\r\ncontent", redirection, hostname, port);
    }

    void PostWithStreamAndRedirect(infra::BoundedConstString redirection, infra::BoundedConstString hostname, uint16_t port)
    {
        Connect();
        FillLimitedStream();
        client.Subject().Post("/api/thing", 7);
        CheckContentAndRedirect("POST /api/thing HTTP/1.1\r\nHost:localhost\r\nContent-Length:7\r\n\r\ncontent", redirection, hostname, port);
    }

    void PostWithContentSizeAndRedirect(infra::BoundedConstString redirection, infra::BoundedConstString hostname, uint16_t port)
    {
        Connect();
        FillStream();
        client.Subject().Post("/api/thing");
        CheckContentAndRedirect("POST /api/thing HTTP/1.1\r\nHost:localhost\r\nTransfer-Encoding:chunked\r\n\r\n7\r\ncontent\r\n0\r\n\r\n", redirection, hostname, port);
    }

    void PutAndRedirect(infra::BoundedConstString redirection, infra::BoundedConstString hostname, uint16_t port)
    {
        Connect();
        client.Subject().Put("/api/thing", "content");
        CheckContentAndRedirect("PUT /api/thing HTTP/1.1\r\nHost:localhost\r\nContent-Length:7\r\n\r\ncontent", redirection, hostname, port);
    }

    void PutWithStreamAndRedirect(infra::BoundedConstString redirection, infra::BoundedConstString hostname, uint16_t port)
    {
        Connect();
        FillLimitedStream();
        client.Subject().Put("/api/thing", 7);
        CheckContentAndRedirect("PUT /api/thing HTTP/1.1\r\nHost:localhost\r\nContent-Length:7\r\n\r\ncontent", redirection, hostname, port);
    }

    void PutWithContentSizeAndRedirect(infra::BoundedConstString redirection, infra::BoundedConstString hostname, uint16_t port)
    {
        Connect();
        FillStream();
        client.Subject().Put("/api/thing");
        CheckContentAndRedirect("PUT /api/thing HTTP/1.1\r\nHost:localhost\r\nTransfer-Encoding:chunked\r\n\r\n7\r\ncontent\r\n0\r\n\r\n", redirection, hostname, port);
    }

    void PatchAndRedirect(infra::BoundedConstString redirection, infra::BoundedConstString hostname, uint16_t port)
    {
        Connect();
        client.Subject().Patch("/api/thing", "content");
        CheckContentAndRedirect("PATCH /api/thing HTTP/1.1\r\nHost:localhost\r\nContent-Length:7\r\n\r\ncontent", redirection, hostname, port);
    }

    void DeleteAndRedirect(infra::BoundedConstString redirection, infra::BoundedConstString hostname, uint16_t port)
    {
        Connect();
        client.Subject().Delete("/api/thing", "content");
        CheckContentAndRedirect("DELETE /api/thing HTTP/1.1\r\nHost:localhost\r\nContent-Length:7\r\n\r\ncontent", redirection, hostname, port);
    }

    void CheckContentAndRedirect(infra::BoundedConstString content, infra::BoundedConstString redirection, infra::BoundedConstString hostname, uint16_t port)
    {
        ExecuteAllActions();
        EXPECT_EQ(content, connection.SentDataAsString());

        EXPECT_CALL(connection, AbortAndDestroyMock());
        EXPECT_CALL(connectionFactory, Connect(testing::_)).WillOnce(testing::Invoke([this, hostname, port](services::ClientConnectionObserverFactoryWithNameResolver& factory)
            {
                EXPECT_EQ(hostname, factory.Hostname());
                EXPECT_EQ(port, factory.Port());
                clientConnectionObserverFactory = &factory;
            }));

        connection.SimulateDataReceived(infra::StringAsByteRange(redirection));
        ExecuteAllActions();
    }

    void FillStream()
    {
        EXPECT_CALL(client, SendStreamAvailable(testing::_))
            .WillOnce(testing::Invoke([](infra::SharedPtr<infra::StreamWriter>&& writer)
                {
                    infra::TextOutputStream::WithErrorPolicy stream(*writer);
                    stream << "content";
                }))
            .WillOnce(testing::Invoke([](infra::SharedPtr<infra::StreamWriter>&& writer) {}))
            .WillOnce(testing::Invoke([](infra::SharedPtr<infra::StreamWriter>&& writer)
                {
                    infra::TextOutputStream::WithErrorPolicy stream(*writer);
                    stream << "content";
                }))
            .WillOnce(testing::Invoke([](infra::SharedPtr<infra::StreamWriter>&& writer) {}));
    }

    void FillLimitedStream()
    {
        EXPECT_CALL(client, SendStreamAvailable(testing::_))
            .WillOnce(testing::Invoke([](infra::SharedPtr<infra::StreamWriter>&& writer)
                {
                    infra::TextOutputStream::WithErrorPolicy stream(*writer);
                    stream << "content";
                }))
            .WillOnce(testing::Invoke([](infra::SharedPtr<infra::StreamWriter>&& writer) {}))
            .WillOnce(testing::Invoke([](infra::SharedPtr<infra::StreamWriter>&& writer)
                {
                    infra::TextOutputStream::WithErrorPolicy stream(*writer);
                    stream << "content";
                }));
    }

    void ConnectionRefused()
    {
        EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::NotFound));
        EXPECT_CALL(client, BodyComplete());
        EXPECT_CALL(client, Detaching());
        clientConnectionObserverFactory->ConnectionFailed(services::ClientConnectionObserverFactoryWithNameResolver::ConnectFailReason::refused);
    }

    void CheckRedirection(infra::BoundedConstString request, infra::BoundedConstString response)
    {
        clientConnectionObserverFactory->ConnectionEstablished([this](infra::SharedPtr<services::ConnectionObserver> connectionObserver)
            {
                connection.Attach(connectionObserver);
            });

        connection.Reset();

        ExecuteAllActions();
        EXPECT_EQ(request, connection.SentDataAsString());

        EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
        EXPECT_CALL(connection, AckReceivedMock());
        EXPECT_CALL(client, BodyComplete());
        connection.SimulateDataReceived(infra::StringAsByteRange(response));
        ExecuteAllActions();
    }

    testing::StrictMock<services::HttpClientObserverMock> client;
    testing::StrictMock<services::ConnectionFactoryWithNameResolverMock> connectionFactory;
    testing::StrictMock<services::HttpClientObserverFactoryMock> factory;
    services::HttpClientConnectorWithNameResolverImpl<services::HttpClientImplWithRedirection::WithRedirectionUrlSize<256>, services::ConnectionFactoryWithNameResolver&> connector{ connectionFactory, connectionFactory };
    testing::StrictMock<services::ConnectionStubWithAckReceivedMock> connection;
    infra::SharedPtr<services::Connection> connectionPtr{ infra::UnOwnedSharedPtr(connection) };
    infra::SharedPtr<services::HttpClientObserver> clientPtr{ infra::UnOwnedSharedPtr(client) };
    services::ClientConnectionObserverFactoryWithNameResolver* clientConnectionObserverFactory = nullptr;
};

TEST_F(HttpClientImplWithRedirectionTest, Get_request_is_executed)
{
    Connect();
    client.Subject().Get("/api/thing");

    ExecuteAllActions();
    EXPECT_EQ("GET /api/thing HTTP/1.1\r\nHost:localhost\r\n\r\n", connection.SentDataAsString());

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::OK));
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, BodyComplete());
    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n")));
    ExecuteAllActions();
}

TEST_F(HttpClientImplWithRedirectionTest, Get_request_is_forwarded_but_connection_fails)
{
    GetAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);
    ConnectionRefused();
}

TEST_F(HttpClientImplWithRedirectionTest, Get_request_is_forwarded_https)
{
    GetAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:https://newaddress/newpath\r\n\r\n", "newaddress", 443);
    ConnectionRefused();
}

TEST_F(HttpClientImplWithRedirectionTest, Get_request_is_forwarded_unknown_scheme)
{
    GetAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:unknown://newaddress/newpath\r\n\r\n", "newaddress", 80);
    ConnectionRefused();
}

TEST_F(HttpClientImplWithRedirectionTest, Get_request_is_forwarded_to_port)
{
    GetAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress:1234/newpath\r\n\r\n", "newaddress", 1234);
    ConnectionRefused();
}

TEST_F(HttpClientImplWithRedirectionTest, Get_request_is_forwarded_to_port_with_ignored_username)
{
    GetAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://user@newaddress:1234/newpath\r\n\r\n", "newaddress", 1234);
    ConnectionRefused();
}

TEST_F(HttpClientImplWithRedirectionTest, redirect_fails_after_status_error)
{
    GetAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);

    clientConnectionObserverFactory->ConnectionEstablished([this](infra::SharedPtr<services::ConnectionObserver> connectionObserver)
        {
            connection.Attach(connectionObserver);
        });

    connection.Reset();

    ExecuteAllActions();
    EXPECT_EQ("GET /newpath HTTP/1.1\r\nHost:newaddress\r\n\r\n", connection.SentDataAsString());

    EXPECT_CALL(connection, AbortAndDestroyMock());
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, Detaching());

    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.0blabla 200 Success\r\nContent-Length:0\r\n\r\n")));
    ExecuteAllActions();
}

TEST_F(HttpClientImplWithRedirectionTest, redirect_fails_after_incorrect_version)
{
    GetAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);

    clientConnectionObserverFactory->ConnectionEstablished([this](infra::SharedPtr<services::ConnectionObserver> connectionObserver)
        {
            connection.Attach(connectionObserver);
        });

    connection.Reset();

    ExecuteAllActions();
    EXPECT_EQ("GET /newpath HTTP/1.1\r\nHost:newaddress\r\n\r\n", connection.SentDataAsString());

    EXPECT_CALL(connection, AbortAndDestroyMock());
    EXPECT_CALL(connection, AckReceivedMock());
    EXPECT_CALL(client, Detaching());

    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/5.0 200 Success\r\nContent-Length:0\r\n\r\n")));
    ExecuteAllActions();
}

TEST_F(HttpClientImplWithRedirectionTest, redirect_fails_after_headers_too_long)
{
    Connect();
    client.Subject().Get("/api/thing");

    ExecuteAllActions();
    EXPECT_EQ("GET /api/thing HTTP/1.1\r\nHost:localhost\r\n\r\n", connection.SentDataAsString());

    EXPECT_CALL(client, StatusAvailable(services::HttpStatusCode::NotFound));
    EXPECT_CALL(client, BodyComplete());
    EXPECT_CALL(connection, AckReceivedMock());

    connection.SimulateDataReceived(infra::StringAsByteRange(infra::BoundedConstString("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\nheader:012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789\r\n\r\n\r\n")));
    ExecuteAllActions();
}

TEST_F(HttpClientImplWithRedirectionTest, Get_request_is_forwarded)
{
    GetAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);
    CheckRedirection("GET /newpath HTTP/1.1\r\nHost:newaddress\r\n\r\n", "HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n");
}

TEST_F(HttpClientImplWithRedirectionTest, Head_request_is_forwarded)
{
    HeadAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);
    CheckRedirection("HEAD /newpath HTTP/1.1\r\nHost:newaddress\r\n\r\n", "HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n");
}

TEST_F(HttpClientImplWithRedirectionTest, Connect_request_is_forwarded)
{
    ConnectAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);
    CheckRedirection("CONNECT /newpath HTTP/1.1\r\nHost:newaddress\r\n\r\n", "HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n");
}

TEST_F(HttpClientImplWithRedirectionTest, Options_request_is_forwarded)
{
    OptionsAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);
    CheckRedirection("OPTIONS /newpath HTTP/1.1\r\nHost:newaddress\r\n\r\n", "HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n");
}

TEST_F(HttpClientImplWithRedirectionTest, Post_request_is_forwarded)
{
    PostAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);
    CheckRedirection("POST /newpath HTTP/1.1\r\nHost:newaddress\r\nContent-Length:7\r\n\r\ncontent", "HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n");
}

TEST_F(HttpClientImplWithRedirectionTest, Post_request_with_content_size_is_forwarded)
{
    PostWithContentSizeAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);
    CheckRedirection("POST /newpath HTTP/1.1\r\nHost:newaddress\r\nTransfer-Encoding:chunked\r\n\r\n7\r\ncontent\r\n0\r\n\r\n", "HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n");
}

TEST_F(HttpClientImplWithRedirectionTest, Post_request_with_stream_is_forwarded)
{
    PostWithStreamAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);
    CheckRedirection("POST /newpath HTTP/1.1\r\nHost:newaddress\r\nContent-Length:7\r\n\r\ncontent", "HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n");
}

TEST_F(HttpClientImplWithRedirectionTest, Put_request_is_forwarded)
{
    PutAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);
    CheckRedirection("PUT /newpath HTTP/1.1\r\nHost:newaddress\r\nContent-Length:7\r\n\r\ncontent", "HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n");
}

TEST_F(HttpClientImplWithRedirectionTest, Put_request_with_content_size_is_forwarded)
{
    PutWithContentSizeAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);
    CheckRedirection("PUT /newpath HTTP/1.1\r\nHost:newaddress\r\nTransfer-Encoding:chunked\r\n\r\n7\r\ncontent\r\n0\r\n\r\n", "HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n");
}

TEST_F(HttpClientImplWithRedirectionTest, Put_request_with_stream_is_forwarded)
{
    PutWithStreamAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);
    CheckRedirection("PUT /newpath HTTP/1.1\r\nHost:newaddress\r\nContent-Length:7\r\n\r\ncontent", "HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n");
}

TEST_F(HttpClientImplWithRedirectionTest, Patch_request_is_forwarded)
{
    PatchAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);
    CheckRedirection("PATCH /newpath HTTP/1.1\r\nHost:newaddress\r\nContent-Length:7\r\n\r\ncontent", "HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n");
}

TEST_F(HttpClientImplWithRedirectionTest, Delete_request_is_forwarded)
{
    DeleteAndRedirect("HTTP/1.0 307 Redirect\r\nLocation:http://newaddress/newpath\r\n\r\n", "newaddress", 80);
    CheckRedirection("DELETE /newpath HTTP/1.1\r\nHost:newaddress\r\nContent-Length:7\r\n\r\ncontent", "HTTP/1.0 200 Success\r\nContent-Length:0\r\n\r\n");
}
