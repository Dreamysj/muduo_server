#include "mysqldb.hpp"
#include <glog/logging.h>
#include <string>

using std::string;
// 数据库配置信息
static string server = "127.0.0.1";
static string user = "root";
static string password = "123456";
static string dbname = "chat";

// 初始化数据库连接
MySQL::MySQL()
{
    conn_ = mysql_init(nullptr);
}

// 释放数据库连接资源
MySQL::~MySQL()
{
    if (conn_ != nullptr)
        mysql_close(conn_);
}

// 连接数据库
bool MySQL::connect()
{
    MYSQL *p = mysql_real_connect(conn_, server.c_str(), user.c_str(),
                                  password.c_str(), dbname.c_str(), 3306, nullptr, 0);
    if (p != nullptr)
    {
        // C和C++代码默认的编码字符是ASCII，如果不设置，在查询中文时会出现乱码，设置字符集为utf8mb64可以支持中文和表情等特殊字符
        mysql_query(conn_, "set names utf8mb4");
        LOG(INFO) << "mysql连接成功!";
    }
    else
    {
        LOG(INFO) << "mysql连接失败!";
        LOG(ERROR) << mysql_error(conn_);
    }
    return p;
}

// 更新操作
bool MySQL::update(string sql)
{
    if (mysql_query(conn_, sql.c_str()))
    {
        LOG(INFO) << sql << "更新失败!";
        LOG(ERROR) << mysql_error(conn_);
        return false;
    }
    return true;
}

// 查询操作
MYSQL_RES *MySQL::query(string sql)
{
    if (mysql_query(conn_, sql.c_str()))
    {
        LOG(INFO) << sql << "查询失败!";
        LOG(ERROR) << mysql_error(conn_);
        return nullptr;
    }
    return mysql_use_result(conn_);
}

// 字符串转义，防止SQL注入
string MySQL::escape(const string &str)
{
    if (conn_ == nullptr)
        return str;
    char *escaped = new char[str.size() * 2 + 1];
    mysql_real_escape_string(conn_, escaped, str.c_str(), str.size());
    string result(escaped);
    delete[] escaped;
    return result;
}

// 获取连接
MYSQL *MySQL::getConnection()
{
    return conn_;
}