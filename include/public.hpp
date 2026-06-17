#ifndef PUBLIC_H
#define PUBLIC_H

/*
server和client的公共文件
*/
enum EnMsgType
{
    //注册与登录
    LOGIN_MSG = 1, // 登录消息
    REG_MSG=2, // 注册消息
    //注册与登录响应
    LOGIN_MSG_ACK=3, // 登录响应消息
    REG_MSG_ACK=4, // 注册响应消息
    //业务相关
    LOGINOUT_MSG=5, // 登出消息
    ONE_CHAT_MSG=6, // 单人聊天消息
    ADD_FRIEND_MSG=7, // 添加好友消息
    CREATE_GROUP_MSG=8, // 创建群组消息
    ADD_GROUP_MSG=9, // 加入群组消息
    GROUP_CHAT_MSG=10, // 群聊消息
};

#endif