#ifndef CHATCLIENT_HPP
#define CHATCLIENT_HPP

#include <string>
#include <functional>
#include <unordered_map>
#include <semaphore>
#include <thread>
#include <atomic>
using std::string;

#include "json.hpp"
using json = nlohmann::json;

// 聊天客户端类，管理socket连接与消息收发
class ChatClient
{
public:
    ChatClient();
    ~ChatClient();

    // 连接服务器
    bool connect(const string &ip, uint16_t port);
    // 断开连接
    void disconnect();
    // 发送消息
    bool send(const json &js);
    // 是否已连接
    bool isConnected() const;

    // 消息处理器类型
    using MsgHandler = std::function<void(json &)>;
    // 注册消息处理器
    void setMsgHandler(int msgid, MsgHandler handler);

    // 等待/通知响应（登录/注册同步用）
    void waitForResponse();
    void notifyResponse();

private:
    // 接收循环（运行在子线程）
    void receiveLoop();

    int clientfd_;
    std::unordered_map<int, MsgHandler> msgHandlerMap_;
    std::binary_semaphore sem_;
    std::jthread receiveThread_;
};

#endif
