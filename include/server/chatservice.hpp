#ifndef CHATSERVICE_H
#define CHATSERVICE_H

#include <muduo/net/TcpConnection.h>
#include <unordered_map>
#include <functional>
#include <mutex>
using namespace muduo;
using namespace muduo::net;

#include "redis.hpp"
#include "json.hpp"
#include "usermodel.hpp"
#include "offlinemessagemodel.hpp"
#include "friendmodel.hpp"
#include "groupmodel.hpp"
#include "groupusermodel.hpp"
using json = nlohmann::json;

// 表示处理消息的事件回调方法类型
using MsgHandler = std::function<void(const TcpConnectionPtr &conn, json &js, Timestamp)>;

// 聊天服务器业务类
class ChatService
{
public:
    // 获取单例对象的接口函数
    static ChatService *instance();
    // 处理登录业务
    void login(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 处理注册业务
    void reg(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 处理单人聊天业务
    void oneChat(const TcpConnectionPtr &conn, json &js, Timestamp time);
    //添加好友业务
    void addFriend(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 创建群组业务
    void createGroup(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 加入群组业务
    void addGroup(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 群聊业务
    void groupChat(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 获取消息对应的处理器
    MsgHandler getHandler(int msgid); // 参数类型为std::function<void(const TcpConnectionPtr &conn, json &js, Timestamp)>
    // 处理用户登出业务
    void loginout(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 处理客户端异常退出
    void clientCloseException(const TcpConnectionPtr &conn);
    // 服务器异常，重置服务状态
    void reset();
    // 处理redis消息
    void handleRedisMessage(int userid, string msg);
private:
    ChatService();

    // 存储消息id和其对应的业务处理方法
    std::unordered_map<int, MsgHandler> msgHandlerMap_;
    // 存储在线用户的通信连接
    std::unordered_map<int, TcpConnectionPtr> userConnMap_;
    // 定义互斥锁，保证_userConnMap的线程安全
    std::mutex connMutex_;

    // 数据操作类对象
    UserModel userModel_;
    // 离线消息数据操作类对象
    OffLineMsgModel offLineMsgModel_;
    // 好友信息数据操作类对象
    FriendModel friendModel_;
    // 群组信息数据操作类对象
    GroupModel groupModel_;
    // 群组用户数据操作类对象
    GroupUserModel groupUserModel_;
    //redis操作对象
    Redis redis_;
};

#endif