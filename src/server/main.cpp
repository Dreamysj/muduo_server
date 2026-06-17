#include "chatserver.hpp"
#include "chatservice.hpp"
#include <iostream>
#include <string>
#include <signal.h>
#include <glog/logging.h>
using std::cerr;
using std::endl;
using std::string;

//处理服务器重置的信号处理函数
void resetHandler(int sig)
{
    ChatService::instance()->reset();
    exit(0);
}

int main(int argc, char *argv[])
{
    google::InitGoogleLogging(argv[0]);
    FLAGS_log_dir = "./log";
    FLAGS_max_log_size=100;
    string ip = "127.0.0.1";
    uint16_t port = 7000;

    if (argc >= 2)
    {
        port = atoi(argv[1]);
    }
    if (argc >= 3)
    {
        ip = argv[2];
    }

    signal(SIGUSR1, resetHandler);
    EventLoop loop;
    InetAddress addr(ip, port);
    ChatServer server(&loop, addr, "ChatServer");

    server.start();
    loop.loop();
    return 0;
}