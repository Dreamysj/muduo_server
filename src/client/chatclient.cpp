#include "chatclient.hpp"
#include <iostream>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
using std::cerr;
using std::endl;

ChatClient::ChatClient()
    : clientfd_(-1), sem_(0)
{
}

ChatClient::~ChatClient()
{
    disconnect();
}

bool ChatClient::connect(const string &ip, uint16_t port)
{
    clientfd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (clientfd_ == -1)
    {
        cerr << "socket create error" << endl;
        return false;
    }

    sockaddr_in server;
    memset(&server, 0, sizeof(sockaddr_in));
    server.sin_family = AF_INET;
    server.sin_port = htons(port);
    server.sin_addr.s_addr = inet_addr(ip.c_str());

    if (-1 == ::connect(clientfd_, (sockaddr *)&server, sizeof(sockaddr_in)))
    {
        cerr << "connect server error" << endl;
        close(clientfd_);
        clientfd_ = -1;
        return false;
    }

    // 启动接收子线程
    receiveThread_ = std::jthread(&ChatClient::receiveLoop, this);
    return true;
}

void ChatClient::disconnect()
{
    if (clientfd_ != -1)
    {
        close(clientfd_);
        clientfd_ = -1;
    }
}

bool ChatClient::send(const json &js)
{
    if (clientfd_ == -1)
    {
        return false;
    }
    string request = js.dump();
    int len = ::send(clientfd_, request.c_str(), request.size() + 1, 0);
    return len != -1;
}

bool ChatClient::isConnected() const
{
    return clientfd_ != -1;
}

void ChatClient::setMsgHandler(int msgid, MsgHandler handler)
{
    msgHandlerMap_.insert({msgid, std::move(handler)});
}

void ChatClient::waitForResponse()
{
    sem_.acquire();
}

void ChatClient::notifyResponse()
{
    sem_.release();
}

void ChatClient::receiveLoop()
{
    while (true)
    {
        char buffer[1024] = {0};
        int len = recv(clientfd_, buffer, 1024, 0);
        if (len <= 0)
        {
            close(clientfd_);
            clientfd_ = -1;
            exit(0);
        }

        json js = json::parse(buffer);
        int msgid = js["msgid"].get<int>();
        auto it = msgHandlerMap_.find(msgid);
        if (it != msgHandlerMap_.end())
        {
            it->second(js);
        }
    }
}
