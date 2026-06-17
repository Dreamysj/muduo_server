#ifndef GROUPUSER_HPP
#define GROUPUSER_HPP
#include "user.hpp"

class GroupUser:public User
{
public:
    GroupUser()=default;
    GroupUser(int id,string name,string password,string state,string grouprole);
    ~GroupUser()=default;

    void setGroupRole(string grouprole);
    string getGroupRole() const noexcept;
private:
    string grouprole_="normal";// 群内角色：创建者、管理员、成员
};
#endif // GROUPUSER_HPP