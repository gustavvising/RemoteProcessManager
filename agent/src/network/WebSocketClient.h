#pragma once

#include <string>

class WebSocketClient
{
public:
    explicit WebSocketClient(const std::string& configFile);

    ~WebSocketClient();

    WebSocketClient(const WebSocketClient&) = delete;
    WebSocketClient& operator=(const WebSocketClient&) = delete;

    void connect();
    void run();

    void send(const std::string& message);
    std::string receive();

    void disconnect();

    bool isConnected() const;

private:
    struct Impl;
    Impl* m_impl;
};