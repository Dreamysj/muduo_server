#include "user.hpp"

User::User(int id=-1, string name="zhangsan", string password="password", string state="offline")
{
    id_ = id;
    name_ = name;
    password_ = password;
    state_ = state;
}

void User::setId(int id)
{
    id_ = id;
}

int User::getId() const noexcept

{
    return id_;
}

void User::setName(string name)
{
    name_ = name;
}

string User::getName() const noexcept
{
    return name_;
}

void User::setPassword(string password)
{
    password_ = password;
}

string User::getPassword() const noexcept
{
    return password_;
}

void User::setState(string state)
{
    state_ = state;
}

string User::getState() const noexcept
{
    return state_;
}