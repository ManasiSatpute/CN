
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <vector>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

SOCKET serverSocket;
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

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in serverAddr = {};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr *)&serverAddr,
         sizeof(serverAddr));

    cout << "UDP Chat Server Started...\n";
    cout << "Waiting for clients...\n";

    while (true)
    {
        char buffer[1024];
        sockaddr_in clientAddr = {};
        int addrLen = sizeof(clientAddr);

        int n = recvfrom(serverSocket, buffer,
                         sizeof(buffer), 0,
                         (sockaddr *)&clientAddr, &addrLen);

        if (n <= 0)
            continue;

        string msg(buffer, n);

        // New client registration
        if (msg.find("JOIN|") == 0)
        {
            if (!isClient(clientAddr))
            {
                clients.push_back(clientAddr);
                cout << msg.substr(5) << " joined the chat.\n";

                broadcastMessage(
                    "SERVER: " + msg.substr(5) + " joined the chat.",
                    clientAddr
                );
            }
        }

        // Client sends a chat message
        else if (msg.find("MSG|") == 0)
        {
            string chat = msg.substr(4);

            cout << chat << endl;
            broadcastMessage(chat, clientAddr);
        }

        // Client disconnects
        else if (msg.find("QUIT|") == 0)
        {
            string name = msg.substr(5);

            for (int i = 0; i < clients.size(); i++)
            {
                if (clients[i].sin_addr.s_addr ==
                    clientAddr.sin_addr.s_addr &&
                    clients[i].sin_port == clientAddr.sin_port)
                {
                    clients.erase(clients.begin() + i);
                    break;
                }
            }

            cout << name << " left the chat.\n";

            broadcastMessage(
                "SERVER: " + name + " left the chat.",
                clientAddr
            );
        }
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
