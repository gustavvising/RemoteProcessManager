#include "WebSocketClient.h"

#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/beast/websocket/ssl.hpp>

#include <boost/asio/connect.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl.hpp>

#include <yaml-cpp/yaml.h>

#include <openssl/err.h>
#include <openssl/ssl.h>

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace beast = boost::beast;
namespace websocket = beast::websocket;
namespace net = boost::asio;
namespace ssl = net::ssl;

using tcp = net::ip::tcp;


struct WebSocketClient::Impl
{
    std::string host;
    std::string port;
    std::string path;
    std::string caFile;

    net::io_context ioContext;

    ssl::context sslContext{
        ssl::context::tls_client
    };

    std::unique_ptr<
        websocket::stream<
        ssl::stream<tcp::socket>
        >
    > websocket;

    bool connected = false;


    explicit Impl(const std::string& configFile)
    {
        loadConfig(configFile);
    }


    void loadConfig(const std::string& configFile)
    {
        YAML::Node config = YAML::LoadFile(configFile);

        if (!config["server"])
        {
            throw std::runtime_error(
                "Missing 'server' section in config.yaml"
            );
        }

        if (!config["server"]["host"])
        {
            throw std::runtime_error(
                "Missing 'server.host' in config.yaml"
            );
        }

        if (!config["server"]["port"])
        {
            throw std::runtime_error(
                "Missing 'server.port' in config.yaml"
            );
        }

        if (!config["server"]["path"])
        {
            throw std::runtime_error(
                "Missing 'server.path' in config.yaml"
            );
        }

        host = config["server"]["host"].as<std::string>();
        port = config["server"]["port"].as<std::string>();
        path = config["server"]["path"].as<std::string>();


        if (!config["tls"])
        {
            throw std::runtime_error(
                "Missing 'tls' section in config.yaml"
            );
        }

        if (!config["tls"]["ca_file"])
        {
            throw std::runtime_error(
                "Missing 'tls.ca_file' in config.yaml"
            );
        }

        caFile = config["tls"]["ca_file"].as<std::string>();


        std::cout << "WebSocket configuration:" << std::endl;
        std::cout << "  Host: " << host << std::endl;
        std::cout << "  Port: " << port << std::endl;
        std::cout << "  Path: " << path << std::endl;
        std::cout << "  CA:   " << caFile << std::endl;
    }


    void connect()
    {
        if (connected)
        {
            return;
        }

        // ---------------------------------------------------------
        // TLS certificate verification
        // ---------------------------------------------------------

        sslContext.load_verify_file(caFile);

        sslContext.set_verify_mode(
            ssl::verify_peer
        );


        // ---------------------------------------------------------
        // Create WebSocket over TLS
        // ---------------------------------------------------------

        websocket = std::make_unique<
            websocket::stream<
            ssl::stream<tcp::socket>
            >
        >(
            ioContext,
            sslContext
        );


        // ---------------------------------------------------------
        // DNS resolution
        // ---------------------------------------------------------

        tcp::resolver resolver{
            ioContext
        };

        auto results = resolver.resolve(
            host,
            port
        );


        // ---------------------------------------------------------
        // TCP connection
        // ---------------------------------------------------------

        auto endpoint = net::connect(
            websocket->next_layer().next_layer(),
            results
        );

        std::cout
            << "TCP connection established to "
            << endpoint
            << '\n';


        // ---------------------------------------------------------
        // TLS SNI
        // ---------------------------------------------------------

        if (!SSL_set_tlsext_host_name(
            websocket->next_layer().native_handle(),
            host.c_str()))
        {
            throw beast::system_error(
                beast::error_code(
                    static_cast<int>(::ERR_get_error()),
                    net::error::get_ssl_category()
                ),
                "Failed to set TLS SNI"
            );
        }


        // ---------------------------------------------------------
        // TLS hostname verification
        // ---------------------------------------------------------

        websocket->next_layer().set_verify_callback(
            ssl::host_name_verification(host)
        );


        // ---------------------------------------------------------
        // TLS handshake
        // ---------------------------------------------------------

        websocket->next_layer().handshake(
            ssl::stream_base::client
        );

        std::cout
            << "TLS handshake successful." << std::endl;


        // ---------------------------------------------------------
        // WebSocket handshake
        // ---------------------------------------------------------
        //
        // The Host header should include the port when using a
        // non-default WebSocket port such as 8080.
        //
        // Keep the original 'host' untouched because it is also
        // used for TLS hostname verification/SNI.
        // ---------------------------------------------------------

        const std::string websocketHost =
            host + ":" + std::to_string(endpoint.port());

        websocket->handshake(
            websocketHost,
            path
        );

        std::cout
            << "WebSocket handshake successful." << std::endl;


        connected = true;

        std::cout
            << "WebSocket connected to wss://"
            << websocketHost
            << path
            << std::endl;
    }


    void run()
    {
        if (!connected)
        {
            throw std::runtime_error(
                "WebSocket is not connected"
            );
        }

        std::cout
            << "WebSocket client running..." << std::endl;


        while (connected)
        {
            try
            {
                beast::flat_buffer buffer;

                websocket->read(buffer);

                std::string message =
                    beast::buffers_to_string(
                        buffer.data()
                    );

                std::cout
                    << "Received: "
                    << message
                    << std::endl;
            }
            catch (const beast::system_error& e)
            {
                if (e.code() ==
                    websocket::error::closed)
                {
                    std::cout
                        << "Server closed the WebSocket." << std::endl;
                }
                else
                {
                    std::cerr
                        << "WebSocket read error: "
                        << e.what()
                        << std::endl;
                }

                connected = false;
            }
        }
    }


    void send(const std::string& message)
    {
        if (!connected)
        {
            throw std::runtime_error(
                "WebSocket is not connected"
            );
        }

        websocket->text(true);

        websocket->write(
            net::buffer(message)
        );
    }


    std::string receive()
    {
        if (!connected)
        {
            throw std::runtime_error(
                "WebSocket is not connected"
            );
        }

        beast::flat_buffer buffer;

        websocket->read(buffer);

        return beast::buffers_to_string(
            buffer.data()
        );
    }


    void disconnect()
    {
        if (!connected)
        {
            return;
        }

        try
        {
            websocket->close(
                websocket::close_code::normal
            );
        }
        catch (const beast::system_error& e)
        {
            std::cerr
                << "WebSocket close error: "
                << e.what()
                << std::endl;
        }

        connected = false;
    }
};


// =============================================================
// Public WebSocketClient
// =============================================================

WebSocketClient::WebSocketClient(
    const std::string& configFile
)
    : m_impl(new Impl(configFile))
{
}


WebSocketClient::~WebSocketClient()
{
    if (m_impl)
    {
        m_impl->disconnect();

        delete m_impl;
        m_impl = nullptr;
    }
}


void WebSocketClient::connect()
{
    m_impl->connect();
}


void WebSocketClient::run()
{
    m_impl->run();
}


void WebSocketClient::send(
    const std::string& message
)
{
    m_impl->send(message);
}


std::string WebSocketClient::receive()
{
    return m_impl->receive();
}


void WebSocketClient::disconnect()
{
    m_impl->disconnect();
}


bool WebSocketClient::isConnected() const
{
    return m_impl->connected;
}