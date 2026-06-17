#include "groupusermodel.hpp"
#include "mysqldb.hpp"

// 获取用户所在的群组信息
GroupUser GroupUserModel::getGroupUser(int userId)
{
    char sql[1024] = {0};
    sprintf(sql, "select id from user where id = %d", userId);

    MySQL mysql;
    GroupUser groupUser;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row != nullptr)
            {
                groupUser.setId(atoi(row[0]));//User对象只需要查询id即可
            }
            mysql_free_result(res);
        }
    }
    return groupUser;
}