#include "redis.hpp"
#include <iostream>
#include <glog/logging.h>

Redis::Redis()
{
    subcontext_ = nullptr;
    pubcontext_ = nullptr;
}

Redis::~Redis()
{
    if (subcontext_ != nullptr)
    {
        redisFree(subcontext_);
    }
    if (pubcontext_ != nullptr)
    {
        redisFree(pubcontext_);
    }
}

bool Redis::connect()
{
    try
    {
        // 连接发布和订阅上下文
        subcontext_ = redisConnect("127.0.0.1", 6379);
        pubcontext_ = redisConnect("127.0.0.1", 6379);
        std::thread th([&]()
                       { observer_channel_message(); }); // 分离线程，后台监听订阅频道的消息
        th.detach();
        LOG(INFO) << "Connected to Redis server successfully";
        return true;
    }
    catch (const std::exception &e)
    {
        LOG(ERROR) << "Failed to connect to Redis!";
        return false;
    }
}

bool Redis::publish(int channel, const std::string &message)
{
    if (pubcontext_ == nullptr)
    {
        LOG(ERROR) << "Publish context is not initialized";
        return false;
    } // 发布消息到指定频道
    redisReply *reply = (redisReply *)redisCommand(pubcontext_, "PUBLISH %d %s", channel, message.c_str()); // 检查发布结果
    if (reply == nullptr)
    {
        LOG(ERROR) << "Failed to publish message: " << pubcontext_->errstr;
        return false;
    }
    freeReplyObject(reply);
    return true;
}

bool Redis::subscribe(int channel)
{
    if (REDIS_ERR == redisAppendCommand(subcontext_, "SUBSCRIBE %d", channel)) // 将订阅命令添加到发送缓冲区
    {
        LOG(ERROR) << "Failed to subscribe to channel: " << subcontext_->errstr;
        return false;
    }
    int done = 0;
    while (!done)
    {
        if (REDIS_ERR == redisBufferWrite(subcontext_, &done)) // 将订阅命令发送到Redis服务器
        {
            LOG(ERROR) << "Failed to write subscribe command: " << subcontext_->errstr;
            return false;
        }
    }
    return true;
}

bool Redis::unsubscribe(int channel)
{
    if (REDIS_ERR == redisAppendCommand(subcontext_, "UNSUBSCRIBE %d", channel)) // 将取消订阅命令添加到发送缓冲区
    {
        LOG(ERROR) << "Failed to unsubscribe from channel: " << subcontext_->errstr;
        return false;
    }
    int done = 0;
    while (!done)
    {
        if (REDIS_ERR == redisBufferWrite(subcontext_, &done)) // 将取消订阅命令发送到Redis服务器
        {
            LOG(ERROR) << "Failed to write unsubscribe command: " << subcontext_->errstr;
            return false;
        }
    }
    return true;
}

void Redis::observer_channel_message()
{
    redisReply *reply = nullptr;
    while (redisGetReply(subcontext_, (void **)&reply) == REDIS_OK) // 循环监听订阅频道的消息
    {
        if (reply != nullptr && reply->element[2] != nullptr && reply->element[2]->str != nullptr)
        {
            int channel = atoi(reply->element[1]->str);
            std::string message(reply->element[2]->str);
            if (noitfyMsgCallback_)
            {
                noitfyMsgCallback_(channel, message); // 调用回调函数处理消息
            }
        }
        freeReplyObject(reply);
    }
}

void Redis::initNotifyCallback(std::function<void(int, std::string)> &&callbackfunc)
{
    noitfyMsgCallback_ = std::move(callbackfunc); // 移动回调函数对象，进行初始化
}