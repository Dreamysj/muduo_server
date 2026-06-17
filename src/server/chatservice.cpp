#include "chatservice.hpp"
#include "public.hpp"
#include <glog/logging.h>
// 获取单例对象的接口函数
ChatService *ChatService::instance()
{
    static ChatService service;
    return &service;
}

// 注册消息以及对应的Handler回调操作
ChatService::ChatService()
{
    // 用户基本业务管理相关事件处理回调注册
    msgHandlerMap_.insert({LOGIN_MSG, std::bind(&ChatService::login, this, _1, _2, _3)});              // 映射登录消息id和处理登录业务的函数
    msgHandlerMap_.insert({REG_MSG, std::bind(&ChatService::reg, this, _1, _2, _3)});                  // 映射注册消息id和处理注册业务的函数
    msgHandlerMap_.insert({LOGINOUT_MSG, std::bind(&ChatService::loginout, this, _1, _2, _3)});        // 映射登出消息id和处理登出业务的函数
    msgHandlerMap_.insert({ONE_CHAT_MSG, std::bind(&ChatService::oneChat, this, _1, _2, _3)});         // 映射单人聊天消息id和处理单人聊天业务的函数
    msgHandlerMap_.insert({ADD_FRIEND_MSG, std::bind(&ChatService::addFriend, this, _1, _2, _3)});     // 映射添加好友消息id和处理添加好友业务的函数
    msgHandlerMap_.insert({CREATE_GROUP_MSG, std::bind(&ChatService::createGroup, this, _1, _2, _3)}); // 映射创建群组消息id和处理创建群组业务的函数
    msgHandlerMap_.insert({ADD_GROUP_MSG, std::bind(&ChatService::addGroup, this, _1, _2, _3)});       // 映射加入群组消息id和处理加入群组业务的函数
    msgHandlerMap_.insert({GROUP_CHAT_MSG, std::bind(&ChatService::groupChat, this, _1, _2, _3)});     // 映射群聊消息id和处理群聊业务的函数

    // 连接redis服务器，设置上报消息的回调函数
    if (redis_.connect())
    {
        redis_.initNotifyCallback(std::bind(&ChatService::handleRedisMessage, this, _1, _2)); // 将ChatService类的成员函数handleRedisMessage绑定为回调函数，处理从redis服务器上报的消息
    }
}

// 获取消息对应的处理器
MsgHandler ChatService::getHandler(int msgid)
{
    // 记录错误日志，msgid没有对应的事件处理回调
    auto it = msgHandlerMap_.find(msgid); // 此处返回的类型为unordered_map<int, MsgHandler>::iterator
    if (it == msgHandlerMap_.end())
    {
        // 如果找不到对应函数，返回一个默认的处理器，空操作
        return [=](const TcpConnectionPtr &conn, json &js, Timestamp)
        {
            LOG(ERROR) << "msgid:" << msgid << "找不到对应函数处理器!";
        };
    }
    else
    {
        return msgHandlerMap_[msgid];
    }
}

// 处理登录业务  msgid=1 id  password
void ChatService::login(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int id = js["id"].get<int>();
    string pwd = js["password"];

    User user = userModel_.query(id);
    if (user.getId() == id && user.getPassword() == pwd)
    {
        if (user.getState() == "online")
        {
            // 该用户已经登录，不允许重复登录
            json response;
            response["msgid"] = LOGIN_MSG_ACK;
            response["errno"] = 2;
            response["errmsg"] = "该账户已经登录，请勿重复登录!";
            conn->send(response.dump()); // 服务器发送消息给客户端，dump()函数将json对象转换为字符串
            return;
        }
        else
        {
            // 登录成功，记录用户连接信息
            {
                std::unique_lock<std::mutex> lock(connMutex_); // 使用互斥锁管理用户连接信息map，保证线程安全
                userConnMap_.insert({id, conn});
            }
            // 用户登录成功后，向redis订阅channel为用户id的消息，以便接收其他服务器转发的消息
            redis_.subscribe(id);
            // 输出用户登录日志
            LOG(INFO) << "用户 " << id << " 登录成功!";
            // 登录成功，更新用户状态信息 offline->online
            user.setState("online");
            userModel_.updateState(user);

            json response;
            response["msgid"] = LOGIN_MSG_ACK;
            response["errno"] = 0;
            response["id"] = user.getId();
            response["name"] = user.getName();
            // 将用户的离线消息查询出来并返回给客户端
            vector<string> offlineMsgVec = offLineMsgModel_.query(id);
            if (!offlineMsgVec.empty())
            {
                response["offlinemsg"] = offlineMsgVec;
                // 将用户的离线消息删除掉
                offLineMsgModel_.remove(id);
            }
            // 将好友列表查询出来并返回给客户端
            LOG(INFO) << "正在查询用户 " << id << " 的好友列表...";
            vector<User> friendVec = friendModel_.query(id);
            if (!friendVec.empty())
            {
                vector<string> friendVecStr;
                for (const auto &friendUser : friendVec)
                {
                    json friendJson;
                    friendJson["id"] = friendUser.getId();
                    friendJson["name"] = friendUser.getName();
                    friendJson["state"] = friendUser.getState();
                    friendVecStr.push_back(friendJson.dump());
                }
                response["friend"] = friendVecStr;
            }

            conn->send(response.dump()); // 服务器发送消息给客户端，dump()函数将json对象转换为字符串
        }
    }
}

// 处理注册业务  msgid=3 name  password
void ChatService::reg(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    string name = js["name"];
    string pwd = js["password"];

    User user;
    user.setName(name);
    user.setPassword(pwd);
    user.setState("offline");
    bool state = userModel_.insert(user);
    if (state)
    {
        // 注册成功
        json response;
        response["msgid"] = REG_MSG_ACK;
        response["errno"] = 0;
        response["id"] = user.getId();
        conn->send(response.dump());
    }
    else
    {
        // 注册失败
        json response;
        response["msgid"] = REG_MSG_ACK;
        response["errno"] = 1;
        response["errmsg"] = "注册失败!";
        conn->send(response.dump());
    }
}

// 处理用户登出业务 msgid=5 id
void ChatService::loginout(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userId = js["id"].get<int>();
    {
        std::unique_lock<std::mutex> lock(connMutex_);
        auto it = userConnMap_.find(userId);
        if (it != userConnMap_.end())
        {
            userConnMap_.erase(it); // 从map表中删除用户的连接信息
        }
    }
    // 更新用户的状态信息 online->offline
    redis_.unsubscribe(userId); // 用户登出后，取消订阅redis服务器上用户id的消息

    User user;
    user.setId(userId);
    user.setState("offline");
    userModel_.updateState(user);
    LOG(INFO) << "用户 " << userId << " 登出成功!";
}

// 处理客户端异常退出 conn连接
void ChatService::clientCloseException(const TcpConnectionPtr &conn)
{
    User user;
    {
        std::unique_lock<std::mutex> lock(connMutex_);
        for (auto it = userConnMap_.begin(); it != userConnMap_.end(); ++it)
        {
            if (it->second == conn)
            {
                // 从map表中删除用户的连接信息
                userConnMap_.erase(it);
                // 更新用户的状态信息 offline->online
                user.setId(it->first);
                break;
            }
        }
    }
    if (user.getId() != -1) // 如果用户id不为-1,即找到对应用户,则进行状态修改
    {
        redis_.unsubscribe(user.getId()); // 用户异常退出后，取消订阅redis服务器上用户id的消息
        user.setState("offline");         // 将用户状态设置为离线
        userModel_.updateState(user);     // 更新用户状态信息
    }
    LOG(ERROR) << "用户异常退出, id为: " << user.getId();
}

// 处理点对点聊天业务 msgid=6 senderid  receiverid  msg
void ChatService::oneChat(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int senderId = js["senderid"].get<int>();
    int receiverId = js["receiverid"].get<int>();
    {
        {
            std::unique_lock<std::mutex> lock(connMutex_);
            auto it = userConnMap_.find(receiverId); // 返回一个迭代器，指向map中键为receiverId的元素，如果找不到则返回userConnMap_.end()
            if (it != userConnMap_.end())
            {
                // 找到对应的通信连接，转发消息给receiverId用户
                it->second->send(js.dump());
                LOG(INFO) << "用户 " << senderId << " 给用户 " << receiverId << " 转发消息成功!";
                return;
            }
        }
        User user = userModel_.query(receiverId);
        if (user.getState() == "online")
        {
            // 用户在线但不在本服务器，转发消息给其他服务器
            redis_.publish(receiverId, js.dump());
            LOG(INFO) << "用户 " << senderId << " 给用户 " << receiverId << " 转发消息成功!";
            return;
        }
        LOG(INFO) << "用户 " << receiverId << " 不在线，保存离线消息!";
        // receiverId用户不在线，保存离线消息
        offLineMsgModel_.insert(receiverId, js.dump());
        LOG(INFO) << "离线消息保存成功，userid: " << receiverId << ", msg: " << js.dump();
    }
}

void ChatService::reset()
{
    // 将在线用户的状态设置为离线
    userModel_.resetState();
    LOG(INFO) << "服务器重置成功!";
}

// 处理添加好友业务 msgid=7 id friendid
void ChatService::addFriend(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userId = js["id"].get<int>();
    int friendId = js["friendid"].get<int>();

    // 将好友关系插入数据库中
    friendModel_.insert(userId, friendId);
    LOG(INFO) << "用户 " << userId << " 添加好友 " << friendId << " 成功!";
}

// 创建群组业务 msgid=8 id groupname groupdesc
void ChatService::createGroup(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userId = js["id"].get<int>();
    string groupName = js["groupname"];
    string groupDesc = js["groupdesc"];

    Group group;
    group.setName(groupName);
    group.setDesc(groupDesc);

    GroupUser groupUser(-1, "", "", "", ""); // 创建一个GroupUser对象，初始值为默认值
    GroupUserModel groupUserModel;
    groupUser = groupUserModel.getGroupUser(userId); // 根据用户id查询用户信息，获取用户id并设置到groupUser对象中,其他属性不需要设置

    if (groupModel_.createGroup(group, groupUser))
    {
        LOG(INFO) << "用户 " << userId << " 创建群组 " << group.getId() << " 成功!";
    }
    else
    {
        LOG(INFO) << "用户 " << userId << " 创建群组失败!";
    }
}

// 加入群组业务 msgid=9 id groupid
void ChatService::addGroup(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userId = js["id"].get<int>();
    int groupId = js["groupid"].get<int>();

    GroupUser groupUser(-1, "", "", "", ""); // 创建一个GroupUser对象，初始值为默认值
    GroupUserModel groupUserModel;
    groupUser = groupUserModel.getGroupUser(userId); // 根据用户id查询用户信息，获取用户id并设置到groupUser对象中,其他属性不需要设置

    if (groupModel_.addGroup(groupUser, groupId, "normal"))
    {
        LOG(INFO) << "用户 " << userId << " 加入群组 " << groupId << " 成功!";
    }
    else
    {
        LOG(INFO) << "用户 " << userId << " 加入群组 " << groupId << " 失败!";
    }
}

// 群聊业务 msgid=10 id groupid msg
void ChatService::groupChat(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userId = js["id"].get<int>();
    int groupId = js["groupid"].get<int>();
    // 查询群组的用户id列表，获取群组成员列表
    vector<int> groupuserid = groupModel_.queryGroupUserId(groupId);
    {
        std::unique_lock<std::mutex> lock(connMutex_);
        for (int userid : groupuserid)
        {
            // 群聊消息不需要发给自己
            if (userid == userId)
            {
                continue;
            }
            auto it = userConnMap_.find(userid);
            if (it != userConnMap_.end())
            {
                // 转发消息
                it->second->send(js.dump());
                LOG(INFO) << "用户 " << userId << " 给用户 " << userid << " 转发群聊消息成功!";
            }
            else
            {
                User user = userModel_.query(userid);
                if (user.getState() == "online")
                {
                    // 用户在线但不在本服务器，转发消息给其他服务器
                    redis_.publish(userid, js.dump());
                    LOG(INFO) << "用户 " << userId << " 给用户 " << userid << " 转发群聊消息成功!";
                    continue;
                }
                else
                { 
                    // 用户不在线，保存离线消息
                    offLineMsgModel_.insert(userid, js.dump());
                    LOG(INFO) << "用户 " << userid << " 不在线，保存群聊离线消息成功!";
                }
            }
        }
    }
}

void ChatService::handleRedisMessage(int userid, string msg)
{
    {
        std::unique_lock<std::mutex> lock(connMutex_);
        auto it = userConnMap_.find(userid);
        if (it != userConnMap_.end())
        {
            // 找到对应的通信连接，转发消息给userid用户
            it->second->send(msg);
            LOG(INFO) << "用户 " << userid << " 转发redis消息成功!";
            return;
        }
    }
    // 用户不在线，保存离线消息
    offLineMsgModel_.insert(userid, msg);
    LOG(INFO) << "用户 " << userid << " 不在线，保存redis离线消息成功!";
}