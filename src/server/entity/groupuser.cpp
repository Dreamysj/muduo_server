#include "groupuser.hpp"

GroupUser::GroupUser(int id, string name, string password, string state, string grouprole)
{
    setId(id);
    setName(name);
    setPassword(password);
    setState(state);
    setGroupRole(grouprole);
}

void GroupUser::setGroupRole(string grouprole)
{
    grouprole_ = grouprole;
}

string GroupUser::getGroupRole() const noexcept
{
    return grouprole_;
}