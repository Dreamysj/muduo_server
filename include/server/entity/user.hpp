#ifndef USER_H
#define USER_H

#include <string>
using std::string;

// User表的ORM类
class User
{
public:
    User() = default;
    User(int id,string name,string password,string state);
    ~User() = default;
    void setId(int id);
    int getId() const noexcept;
    void setName(string name);
    string getName() const noexcept;
    void setPassword(string password);
    string getPassword() const noexcept;
    void setState(string state);
    string getState() const noexcept;

private:
    int id_;
    string name_;
    string password_;
    string state_;
};
#endif