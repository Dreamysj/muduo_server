#include "offlinemessagemodel.hpp"
#include "mysqldb.hpp"
#include <glog/logging.h>

// 将用户的离线消息插入
void OffLineMsgModel::insert(int userid, string msg)
{
    MySQL mysql;
    if (mysql.connect())
    {
        string escapedMsg = mysql.escape(msg);
        char sql[1024] = {0};
        sprintf(sql, "insert into offlinemessage values(%d, '%s')", userid, escapedMsg.c_str());
        mysql.update(sql);
    }
    else
    {
        LOG(ERROR) << "离线消息插入失败，userid: " << userid << ", msg: " << msg << "\n";
    }
}

// 查询用户的离线消息
vector<string> OffLineMsgModel::query(int userid)
{
    // 1. 连接数据库
    MySQL mysql;
    if (mysql.connect())
    {

        vector<string> offlineMsgVec;
        // 2. 查询离线消息
        char sql[1024] = {0};
        sprintf(sql, "select message from offlinemessage where userid = %d", userid);
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res)) != nullptr)
            {
                offlineMsgVec.push_back(row[0]);
            }
            mysql_free_result(res);
        }
        return offlineMsgVec;
    }
    else
    {
        return vector<string>();
    }
}

// 删除用户的离线消息
void OffLineMsgModel::remove(int userid)
{
    MySQL mysql;
    if (mysql.connect())
    {
        char sql[1024] = {0};
        sprintf(sql, "delete from offlinemessage where userid = %d", userid);
        mysql.update(sql);
    }
    else
    {
        LOG(ERROR) << "离线消息删除失败，userid: " << userid << "\n";
    }
}