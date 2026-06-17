#ifndef OFFLINEMESSAGEMODEL_HPP
#define OFFLINEMESSAGEMODEL_HPP

#include <string>
#include <vector>
using std::string;
using std::vector;

class OffLineMsgModel
{
public:
    //将用户的离线消息插入
    void insert(int userid, string msg);
    
    //查询用户的离线消息
    vector<string> query(int userid);

    //删除用户的离线消息
    void remove(int userid);
};

#endif // OFFLINEMESSAGEMODEL_HPP