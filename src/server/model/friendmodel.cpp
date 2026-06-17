#include "friendmodel.hpp"
#include "mysqldb.hpp"

// 添加好友关系
void FriendModel::insert(int userId, int friendId)
{
    // 将好友关系插入数据库中
    char sql[1024] = {0};
    sprintf(sql, "insert into friend(user_id, friend_id) values(%d, %d)", userId, friendId);

    MySQL mysql;
    if (mysql.connect())
    {
        mysql.update(sql);
    }
}

// 查询好友列表
std::vector<User> FriendModel::query(int userId)
{
    // 从数据库中查询好友列表
    char sql[1024] = {0};
    sprintf(sql, "select user.id,user.name,user.state from user join friend on user.id=friend.friend_id where friend.user_id=%d", userId);

    std::vector<User> friendVec;
    MySQL mysql;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res)) != nullptr)
            {
                User user;
                user.setId(atoi(row[0]));
                user.setName(row[1]);
                user.setState(row[2]);
                friendVec.push_back(user);
            }
            mysql_free_result(res);
        }
    }
    return friendVec;
}