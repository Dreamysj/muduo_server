#ifndef GROUPMODEL_HPP
#define GROUPMODEL_HPP
#include "group.hpp"
#include "groupuser.hpp"

class GroupModel
{
public:
    //创建群组
    bool createGroup(Group &group,GroupUser &groupuser);
    //加入群组
    bool addGroup(GroupUser &groupuser, int groupid, std::string grouprole);
    //查询用户所在的群组信息
    vector<Group> queryGroupInfo(int userid);
    //根据groupid查询群组信息(用户自己除外)
    Group queryGroupById(int groupid);
    //根据groupid查询群组用户id列表
    vector<int> queryGroupUserId(int groupid);
};
#endif // GROUPMODEL_HPP