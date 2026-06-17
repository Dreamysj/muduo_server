#ifndef GROUPUSERMODEL_HPP
#define GROUPUSERMODEL_HPP

#include "groupuser.hpp"

class GroupUserModel
{
public:
    GroupUserModel() = default;
    ~GroupUserModel() = default;
    GroupUser getGroupUser(int userId);
private:
};

#endif // GROUPUSERMODEL_HPP