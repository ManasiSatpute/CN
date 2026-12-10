
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <vector>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

vector<sockaddr_in> clients;

// Check whether client is already registered
bool isClient(sockaddr_in addr)
{
    for (int i = 0; i < clients.size(); i++)
    {
        if (clients[i].sin_addr.s_addr == addr.sin_addr.s_addr &&
            clients[i].sin_port == addr.sin_port)
            return true;
    }
    return false;
}

// Send message to all clients except sender
void broadcastMessage(string msg, sockaddr_in sender)
{
    for (int i = 0; i < clients.size(); i++)
    {
        if (clients[i].sin_addr.s_addr != sender.sin_addr.s_addr ||
            clients[i].sin_port != sender.sin_port)
        {
            sendto(serverSocket, msg.c_str(), (int)msg.size(), 0,
                   (sockaddr *)&clients[i], sizeof(clients[i]));
        }
    }
}
