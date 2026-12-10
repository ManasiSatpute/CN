
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <vector>
#include <thread>
#include <mutex>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

vector<SOCKET> clients;
mutex mtx;

// Send complete message
bool sendAll(SOCKET s, const string &msg)
{
    int total = 0;
    int length = (int)msg.size();

    while (total < length)
    {
        int n = send(s, msg.c_str() + total,
                     length - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

// Send message to all clients except sender
void broadcastMessage(const string &msg, SOCKET sender)
{
    lock_guard<mutex> lock(mtx);

    for (int i = 0; i < (int)clients.size(); i++)
    {
        if (clients[i] != sender)
        {
            sendAll(clients[i], msg);
        }
    }
}

// Handle each connected client
void handleClient(SOCKET clientSocket)
{
    char buffer[1024];
    string pending;

    while (true)
    {
        int n = recv(clientSocket, buffer,
                     sizeof(buffer), 0);

        if (n <= 0)
            break;

        pending.append(buffer, n);

        size_t pos;

        while ((pos = pending.find('\n')) != string::npos)
        {
            string message = pending.substr(0, pos);
            pending.erase(0, pos + 1);

            if (message == "/quit")
                goto disconnect;

            cout << message << endl;

            broadcastMessage(message + "\n", clientSocket);
        }
    }

disconnect:

    {
        lock_guard<mutex> lock(mtx);

        for (int i = 0; i < (int)clients.size(); i++)
        {
            if (clients[i] == clientSocket)
            {
                clients.erase(clients.begin() + i);
                break;
            }
        }
    }

    closesocket(clientSocket);
    cout << "A client disconnected.\n";
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr = {};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr *)&serverAddr,
         sizeof(serverAddr));

    listen(serverSocket, 5);

    cout << "Chat Server Started...\n";
    cout << "Waiting for clients...\n";

    while (true)
    {
        SOCKET clientSocket = accept(serverSocket, NULL, NULL);

        if (clientSocket == INVALID_SOCKET)
            continue;

        {
            lock_guard<mutex> lock(mtx);
            clients.push_back(clientSocket);
        }

        cout << "New client connected.\n";

        thread t(handleClient, clientSocket);
        t.detach();
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
