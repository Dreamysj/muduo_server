#ifndef GROUP_HPP
#define GROUP_HPP
#include <string>
#include <vector>
using std::string;
using std::vector;
#include "groupuser.hpp"

class Group {
public:
    Group() = default;
    Group(int id, const string &name, const string &desc);
    ~Group() = default;
    int getId() const;
    string getName() const;
    string getDesc() const;
    void setId(int id);
    void setName(const string &name);
    void setDesc(const string &desc);
    vector<GroupUser> &getUsers();
private:
    int id_;
    string name_;
    string desc_;
    vector<GroupUser> groupUsers_; // 群成员列表
};
#endif // GROUP_HPP