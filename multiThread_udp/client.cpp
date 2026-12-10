
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <atomic>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

SOCKET clientSocket;
sockaddr_in serverAddr;
atomic<bool> running(true);

// Receiving thread
void receiveMessages()
{
    char buffer[1024];

    while (running)
    {
        sockaddr_in fromAddr = {};
        int addrLen = sizeof(fromAddr);

        int n = recvfrom(clientSocket, buffer,
                         sizeof(buffer), 0,
                         (sockaddr *)&fromAddr, &addrLen);

        if (n > 0)
        {
            cout << "\n" << string(buffer, n) << endl;
            cout << "Enter message: ";
            cout.flush();
        }
    }
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    // Set receive timeout so thread can stop
    DWORD timeout = 500;
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
               (char *)&timeout, sizeof(timeout));

    serverAddr = {};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);

    inet_pton(AF_INET, "127.0.0.1",
              &serverAddr.sin_addr);

    string name;

    cout << "Enter your name: ";
    getline(cin, name);

    // Register with server
    string joinMsg = "JOIN|" + name;

    sendto(clientSocket, joinMsg.c_str(),
           (int)joinMsg.size(), 0,
           (sockaddr *)&serverAddr, sizeof(serverAddr));

    cout << "Connected to UDP Chat Server!\n";
    cout << "Type /quit to exit.\n";

    // Start receiving thread
    thread receiver(receiveMessages);

    string message;

    while (running)
    {
        cout << "Enter message: ";
        getline(cin, message);

        if (message == "/quit")
        {
            string quitMsg = "QUIT|" + name;

            sendto(clientSocket, quitMsg.c_str(),
                   (int)quitMsg.size(), 0,
                   (sockaddr *)&serverAddr,
                   sizeof(serverAddr));

            running = false;
            break;
        }

        string fullMessage = "MSG|" + name + ": " + message;

        sendto(clientSocket, fullMessage.c_str(),
               (int)fullMessage.size(), 0,
               (sockaddr *)&serverAddr,
               sizeof(serverAddr));
    }

    receiver.join();

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
