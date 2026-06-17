#include "groupmodel.hpp"
#include "mysqldb.hpp"

// 创建群组
bool GroupModel::createGroup(Group &group, GroupUser &groupuser)
{
    // 1. 插入group表，生成groupid
    {
        MySQL mysql;
        if (mysql.connect())
        {
            string escapedName = mysql.escape(group.getName());
            string escapedDesc = mysql.escape(group.getDesc());
            char sql[1024] = {0};
            sprintf(sql, "insert into `group`(groupname, groupdesc) values('%s', '%s')",
                    escapedName.c_str(), escapedDesc.c_str());
            if (mysql.update(sql))
            {
                group.setId(mysql.getConnection()->insert_id);
            }
        }
    }//添加作用域，释放mysql对象，避免占用数据库连接

    // 2. 将创建者信息插入groupmember表
    {
        MySQL mysql;
        if (mysql.connect())
        {
            char sql[1024] = {0};
            sprintf(sql, "insert into groupmember(groupid, userid, grouprole) values(%d, %d, 'creator')",
                    group.getId(), groupuser.getId());
            if (mysql.update(sql))
            {
                groupuser.setGroupRole("creator");
                return true;
            }
        }
    }
    return false;
}

// 加入群组
bool GroupModel::addGroup(GroupUser &groupuser, int groupid, std::string grouprole)
{
    MySQL mysql;
    if (mysql.connect())
    {
        string escapedRole = mysql.escape(grouprole);
        char sql[1024] = {0};
        sprintf(sql, "insert into groupmember(groupid, userid, grouprole) values(%d, %d, '%s')",
                groupid, groupuser.getId(), escapedRole.c_str());
        if (mysql.update(sql))
        {
            groupuser.setGroupRole(grouprole);
            return true;
        }
    }
    return false;
}

// 查询用户所在的群组信息
vector<Group> GroupModel::queryGroupInfo(int userid)
{
    vector<Group> groupVec;
    /*
    1. 先根据userid在groupmember表中查询出该用户所属的群组id和角色信息
    2. 再根据群组id查询group表，获取群组的详细信息
    */
    // 获取群组id,群组名称，群组描述
    char sql[1024] = {0};
    sprintf(sql, "select `group`.id, `group`.groupname, `group`.groupdesc \
            from `group` join groupmember on groupmember.groupid = `group`.id where groupmember.userid = %d",
            userid);
    {
        MySQL mysql;
        if (mysql.connect())
        {
            MYSQL_RES *res = mysql.query(sql);
            if (res != nullptr)
            {
                MYSQL_ROW row;
                while ((row = mysql_fetch_row(res)) != nullptr)
                {
                    Group group(atoi(row[0]), row[1], row[2]);
                    groupVec.push_back(group);
                }
                mysql_free_result(res);
            }
        }
    }
    // 获取群组成员信息
    for (Group &group : groupVec)
    {
        sql[1024] = {0};
        sprintf(sql, "select user.id, user.name, user.state, groupmember.grouprole \
            from groupmember join user on groupmember.userid = user.id where groupmember.groupid = %d",
                group.getId());
        {
            MySQL mysql;
            if (mysql.connect())
            {
                MYSQL_RES *res = mysql.query(sql);
                if (res != nullptr)
                {
                    MYSQL_ROW row;
                    while ((row = mysql_fetch_row(res)) != nullptr)
                    {
                        GroupUser groupUser(atoi(row[0]), row[1], "", row[2], row[3]);
                        group.getUsers().push_back(groupUser);
                    }
                    mysql_free_result(res);
                }
            }
        }
    }
    return groupVec;
}

// 根据groupid查询群组信息(用户自己除外)
Group GroupModel::queryGroupById(int groupid)
{
    char sql[1024] = {0};
    sprintf(sql, "select `group`.id, `group`.groupname, `group`.groupdesc from `group` where `group`.id = %d", groupid);

    MySQL mysql;
    Group group(-1, "", "");
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row != nullptr)
            {
                group.setId(atoi(row[0]));
                group.setName(row[1]);
                group.setDesc(row[2]);
            }
            mysql_free_result(res);
        }
    }
    return group;
}

// 根据groupid查询群组用户id列表
vector<int> GroupModel::queryGroupUserId(int groupid)
{
    char sql[1024] = {0};
    sprintf(sql, "select userid from groupmember where groupid = %d", groupid);

    MySQL mysql;
    vector<int> useridVec;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res)) != nullptr)
            {
                useridVec.push_back(atoi(row[0]));
            }
            mysql_free_result(res);
        }
    }
    return useridVec;
}