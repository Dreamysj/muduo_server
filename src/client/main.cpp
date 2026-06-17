#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <ctime>
#include <functional>
#include <unordered_map>
#include <atomic>
using std::atomic_bool;
using std::cerr;
using std::cin;
using std::cout;
using std::endl;
using std::function;
using std::string;
using std::unordered_map;
using std::vector;
using std::chrono::system_clock;

#include "json.hpp"
#include "group.hpp"
#include "user.hpp"
#include "public.hpp"
#include "chatclient.hpp"
using json = nlohmann::json;

// 记录当前登录用户信息
User g_currentUser;
// 记录当前登录用户的好友列表
vector<User> g_currentUserFriendList;
// 记录当前登录用户的群组列表
vector<Group> g_currentUserGroupList;

// 是否处于主菜单循环
bool isMainMenuRunning = false;
// 登录是否成功
atomic_bool g_isLoginSuccess{false};

// 获取系统时间
string getCurrentTime()
{
    auto tt = system_clock::to_time_t(system_clock::now());
    struct tm *ptm = localtime(&tt);
    char date[60] = {0};
    sprintf(date, "%d-%02d-%02d %02d:%02d:%02d",
            (int)ptm->tm_year + 1900, (int)ptm->tm_mon + 1, (int)ptm->tm_mday,
            (int)ptm->tm_hour, (int)ptm->tm_min, (int)ptm->tm_sec);
    return string(date);
}

// 显示当前登录用户的基本信息
void showCurrentUserData()
{
    cout << "======================login user======================" << endl;
    cout << "current login user => id:" << g_currentUser.getId() << " name:" << g_currentUser.getName() << endl;
    cout << "----------------------friend list---------------------" << endl;
    if (!g_currentUserFriendList.empty())
    {
        for (User &user : g_currentUserFriendList)
        {
            cout << user.getId() << " " << user.getName() << " " << user.getState() << endl;
        }
    }
    cout << "----------------------group list----------------------" << endl;
    if (!g_currentUserGroupList.empty())
    {
        for (Group &group : g_currentUserGroupList)
        {
            cout << group.getId() << " " << group.getName() << " " << group.getDesc() << endl;
            for (GroupUser &user : group.getUsers())
            {
                cout << user.getId() << " " << user.getName() << " " << user.getState()
                     << " " << user.getGroupRole() << endl;
            }
        }
    }
    cout << "======================================================" << endl;
}

// 处理注册响应
void handleRegResponse(json &responsejs)
{
    if (0 != responsejs["errno"].get<int>())
    {
        cerr << "name is already exist, register error!" << endl;
    }
    else
    {
        cout << "name register success, userid is " << responsejs["id"]
             << ", do not forget it!" << endl;
    }
}

// 处理登录响应
void handleLoginResponse(ChatClient &client, json &responsejs)
{
    if (0 != responsejs["errno"].get<int>())
    {
        cerr << responsejs["errmsg"] << endl;
        g_isLoginSuccess = false;
    }
    else
    {
        // 记录当前用户信息
        g_currentUser.setId(responsejs["id"].get<int>());
        g_currentUser.setName(responsejs["name"]);

        // 记录好友列表
        if (responsejs.contains("friend"))
        {
            g_currentUserFriendList.clear();

            vector<string> vec = responsejs["friend"];
            for (string &str : vec)
            {
                json js = json::parse(str);
                User user;
                user.setId(js["id"].get<int>());
                user.setName(js["name"]);
                user.setState(js["state"]);
                g_currentUserFriendList.push_back(user);
            }
        }

        // 记录群组列表（服务器暂未下发，预留解析逻辑）
        if (responsejs.contains("groups"))
        {
            g_currentUserGroupList.clear();

            vector<string> vec1 = responsejs["groups"];
            for (string &groupstr : vec1)
            {
                json grpjs = json::parse(groupstr);
                Group group;
                group.setId(grpjs["id"].get<int>());
                group.setName(grpjs["groupname"]);
                group.setDesc(grpjs["groupdesc"]);

                vector<string> vec2 = grpjs["users"];
                for (string &userstr : vec2)
                {
                    GroupUser user;
                    json js = json::parse(userstr);
                    user.setId(js["id"].get<int>());
                    user.setName(js["name"]);
                    user.setState(js["state"]);
                    user.setGroupRole(js["grouprole"]);
                    group.getUsers().push_back(user);
                }

                g_currentUserGroupList.push_back(group);
            }
        }

        // 显示用户基本信息
        showCurrentUserData();

        // 显示离线消息
        if (responsejs.contains("offlinemsg"))
        {
            vector<string> vec = responsejs["offlinemsg"];
            for (string &str : vec)
            {
                json js = json::parse(str);
                if (ONE_CHAT_MSG == js["msgid"].get<int>())
                {
                    cout << js["time"].get<string>() << " [" << js["senderid"] << "]" << js["name"].get<string>()
                         << " said: " << js["msg"].get<string>() << endl;
                }
                else
                {
                    cout << "群消息[" << js["groupid"] << "]:" << js["time"].get<string>() << " [" << js["id"] << "]" << js["name"].get<string>()
                         << " said: " << js["msg"].get<string>() << endl;
                }
            }
        }

        g_isLoginSuccess = true;
    }
}

// 首页菜单处理函数声明
void homeLogin(ChatClient &);
void homeRegister(ChatClient &);
void homeQuit(ChatClient &);

// 首页菜单处理器映射
unordered_map<int, function<void(ChatClient &)>> homeHandlerMap = {
    {1, homeLogin},
    {2, homeRegister},
    {3, homeQuit}};

// 命令处理函数声明
void help(ChatClient &, string);
void chat(ChatClient &, string);
void addfriend(ChatClient &, string);
void creategroup(ChatClient &, string);
void addgroup(ChatClient &, string);
void groupchat(ChatClient &, string);

// 系统支持的命令列表
unordered_map<string, string> commandMap = {
    {"help", "显示所有支持的命令，格式help"},
    {"chat", "一对一聊天，格式chat:friendid:message"},
    {"addfriend", "添加好友，格式addfriend:friendid"},
    {"creategroup", "创建群组，格式creategroup:groupname:groupdesc"},
    {"addgroup", "加入群组，格式addgroup:groupid"},
    {"groupchat", "群聊，格式groupchat:groupid:message"}};

// 命令处理器映射
unordered_map<string, function<void(ChatClient &, string)>> commandHandlerMap = {
    {"help", help},
    {"chat", chat},
    {"addfriend", addfriend},
    {"creategroup", creategroup},
    {"addgroup", addgroup},
    {"groupchat", groupchat}};

// 主聊天页面
void mainMenu(ChatClient &client)
{
    help(client, "");

    char buffer[1024] = {0};
    while (isMainMenuRunning)
    {
        cin.getline(buffer, 1024);
        string commandbuf(buffer);
        string command;
        int idx = commandbuf.find(":");
        if (-1 == idx)
        {
            command = commandbuf;
        }
        else
        {
            command = commandbuf.substr(0, idx);
        }
        auto it = commandHandlerMap.find(command);
        if (it == commandHandlerMap.end())
        {
            cerr << "invalid input command!" << endl;
            continue;
        }

        it->second(client, commandbuf.substr(idx + 1, commandbuf.size() - idx));
    }
}

void help(ChatClient &, string)
{
    cout << "show command list >>> " << endl;
    for (auto &p : commandMap)
    {
        cout << p.first << " : " << p.second << endl;
    }
    cout << endl;
}

void addfriend(ChatClient &client, string str)
{
    int friendid = atoi(str.c_str());
    json js;
    js["msgid"] = ADD_FRIEND_MSG;
    js["id"] = g_currentUser.getId();
    js["friendid"] = friendid;
    string buffer = js.dump();

    int len = client.send(js);
    if (!len)
    {
        cerr << "send addfriend msg error -> " << buffer << endl;
    }
}

void chat(ChatClient &client, string str)
{
    int idx = str.find(":");
    if (-1 == idx)
    {
        cerr << "chat command invalid!" << endl;
        return;
    }

    int friendid = atoi(str.substr(0, idx).c_str());
    string message = str.substr(idx + 1, str.size() - idx);

    json js;
    js["msgid"] = ONE_CHAT_MSG;
    js["senderid"] = g_currentUser.getId();
    js["name"] = g_currentUser.getName();
    js["receiverid"] = friendid;
    js["msg"] = message;
    js["time"] = getCurrentTime();
    string buffer = js.dump();

    int len = client.send(js);
    if (!len)
    {
        cerr << "send chat msg error -> " << buffer << endl;
    }
}

void creategroup(ChatClient &client, string str)
{
    int idx = str.find(":");
    if (-1 == idx)
    {
        cerr << "creategroup command invalid!" << endl;
        return;
    }

    string groupname = str.substr(0, idx);
    string groupdesc = str.substr(idx + 1, str.size() - idx);

    json js;
    js["msgid"] = CREATE_GROUP_MSG;
    js["id"] = g_currentUser.getId();
    js["groupname"] = groupname;
    js["groupdesc"] = groupdesc;
    string buffer = js.dump();

    int len = client.send(js);
    if (!len)
    {
        cerr << "send creategroup msg error -> " << buffer << endl;
    }
}

void addgroup(ChatClient &client, string str)
{
    int groupid = atoi(str.c_str());
    json js;
    js["msgid"] = ADD_GROUP_MSG;
    js["id"] = g_currentUser.getId();
    js["groupid"] = groupid;
    string buffer = js.dump();

    int len = client.send(js);
    if (!len)
    {
        cerr << "send addgroup msg error -> " << buffer << endl;
    }
}

void groupchat(ChatClient &client, string str)
{
    int idx = str.find(":");
    if (-1 == idx)
    {
        cerr << "groupchat command invalid!" << endl;
        return;
    }

    int groupid = atoi(str.substr(0, idx).c_str());
    string message = str.substr(idx + 1, str.size() - idx);

    json js;
    js["msgid"] = GROUP_CHAT_MSG;
    js["id"] = g_currentUser.getId();
    js["name"] = g_currentUser.getName();
    js["groupid"] = groupid;
    js["msg"] = message;
    js["time"] = getCurrentTime();
    string buffer = js.dump();

    int len = client.send(js);
    if (!len)
    {
        cerr << "send groupchat msg error -> " << buffer << endl;
    }
}

// 首页菜单 —— 登录
void homeLogin(ChatClient &client)
{
    int id = 0;
    char pwd[50] = {0};
    cout << "userid:";
    cin >> id;
    cin.get();
    cout << "userpassword:";
    cin.getline(pwd, 50);

    json js;
    js["msgid"] = LOGIN_MSG;
    js["id"] = id;
    js["password"] = pwd;

    g_isLoginSuccess = false;

    if (!client.send(js))
    {
        cerr << "send login msg error" << endl;
    }

    client.waitForResponse();

    if (g_isLoginSuccess)
    {
        isMainMenuRunning = true;
        mainMenu(client);
    }
}

// 首页菜单 —— 注册
void homeRegister(ChatClient &client)
{
    char name[50] = {0};
    char pwd[50] = {0};
    cout << "username:";
    cin.getline(name, 50);
    cout << "userpassword:";
    cin.getline(pwd, 50);

    json js;
    js["msgid"] = REG_MSG;
    js["name"] = name;
    js["password"] = pwd;

    if (!client.send(js))
    {
        cerr << "send reg msg error" << endl;
    }

    client.waitForResponse();
}

// 首页菜单 —— 退出
void homeQuit(ChatClient &client)
{
    if (g_currentUser.getId() != -1)
    {
        json js;
        js["msgid"] = LOGINOUT_MSG;
        js["id"] = g_currentUser.getId();
        js["name"] = g_currentUser.getName();
        string buffer = js.dump();

        if (!client.send(js))
        {
            cerr << "send logout msg error -> " << buffer << endl;
        }
    }

    client.disconnect();
    exit(0);
}

int main(int argc, char **argv)
{
    if (argc < 3)
    {
        cerr << "command invalid! example: ./ChatClient 127.0.0.1 8888" << endl;
        exit(-1);
    }

    char *ip = argv[1];
    uint16_t port = atoi(argv[2]);

    ChatClient client;

    // 注册消息处理器 —— 收到一对一聊天消息
    client.setMsgHandler(ONE_CHAT_MSG, [](json &js)
                         { cout << js["time"].get<string>() << " [" << js["senderid"] << "]" << js["name"].get<string>()
                                << " said: " << js["msg"].get<string>() << endl; });

    // 收到群聊消息
    client.setMsgHandler(GROUP_CHAT_MSG, [](json &js)
                         { cout << "群消息[" << js["groupid"] << "]:" << js["time"].get<string>() << " [" << js["id"] << "]" << js["name"].get<string>()
                                << " said: " << js["msg"].get<string>() << endl; });

    // 收到登录响应
    client.setMsgHandler(LOGIN_MSG_ACK, [&client](json &js)
                         {
        handleLoginResponse(client, js);
        client.notifyResponse(); });

    // 收到注册响应
    client.setMsgHandler(REG_MSG_ACK, [&client](json &js)
                         {
        handleRegResponse(js);
        client.notifyResponse(); });

    // 连接服务器
    if (!client.connect(ip, port))
    {
        exit(-1);
    }

    // 主线程负责用户输入和发送
    for (;;)
    {
        cout << "========================" << endl;
        cout << "1. login" << endl;
        cout << "2. register" << endl;
        cout << "3. quit" << endl;
        cout << "========================" << endl;
        cout << "choice:";
        int choice = 0;
        cin >> choice;
        cin.get(); // 读掉缓冲区残留的回车

        auto it = homeHandlerMap.find(choice);
        if (it != homeHandlerMap.end())
        {
            it->second(client);
        }
        else
        {
            cerr << "invalid input!" << endl;
        }
    }

    return 0;
}
