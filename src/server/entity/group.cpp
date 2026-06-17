#include "group.hpp"

Group::Group(int id, const string &name, const string &desc)
{
    id_ = id;
    name_ = name;
    desc_ = desc;
}

int Group::getId() const
{
    return id_;
}

string Group::getName() const
{
    return name_;
}

string Group::getDesc() const
{
    return desc_;
}

void Group::setId(int id)
{
    id_ = id;
}

void Group::setName(const string &name)
{
    name_ = name;
}

void Group::setDesc(const string &desc)
{
    desc_ = desc;
}

vector<GroupUser> &Group::getUsers()
{
    return groupUsers_;
}