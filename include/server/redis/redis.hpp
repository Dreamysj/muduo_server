#ifndef REDIS_HPP
#define REDIS_HPP

#include <hiredis/hiredis.h>
#include <thread>
#include <functional>

class Redis {
public:
    Redis();
    ~Redis();
    //连接Redis服务器
    bool connect();
    //发布消息到指定频道
    bool publish(int channel, const std::string &message);
    //订阅指定频道并设置回调函数
    bool subscribe(int channel);
    //取消订阅
    bool unsubscribe(int channel);
    //在独立线程中监听订阅频道的消息
    void observer_channel_message();
    //将回调函数初始化
    void initNotifyCallback(std::function<void(int,std::string)> &&callbackfunc);

private:
    redisContext* subcontext_;//订阅上下文
    redisContext* pubcontext_;//发布上下文
    
    std::function<void(int,std::string)> noitfyMsgCallback_;//回调函数
};

#endif // REDIS_HPP