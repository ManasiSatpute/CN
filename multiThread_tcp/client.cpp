
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

SOCKET clientSocket;

// Receiving thread
void receiveMessages()
{
    char buffer[1024];
    string pending;

    while (true)
    {
        int n = recv(clientSocket, buffer,
                     sizeof(buffer), 0);

        if (n <= 0)
        {
            cout << "\nDisconnected from server.\n";
            break;
        }

        pending.append(buffer, n);

        size_t pos;

        while ((pos = pending.find('\n')) != string::npos)
        {
            cout << "\n" << pending.substr(0, pos) << endl;
            pending.erase(0, pos + 1);
        }
    }
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr = {};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);

    // Connect to server on same computer
    inet_pton(AF_INET, "127.0.0.1",
              &serverAddr.sin_addr);

    if (connect(clientSocket, (sockaddr *)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout << "Connection failed!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to Chat Server!\n";

    string name;
    cout << "Enter your name: ";
    getline(cin, name);

    // Start receiving thread
    thread receiver(receiveMessages);

    string message;

    while (true)
    {
        getline(cin, message);

        if (message == "/quit")
        {
            string quitMessage = "/quit\n";
            send(clientSocket, quitMessage.c_str(),
                 (int)quitMessage.size(), 0);
            break;
        }

        string fullMessage = name + ": " + message + "\n";

        int sent = send(clientSocket, fullMessage.c_str(),
                        (int)fullMessage.size(), 0);

        if (sent == SOCKET_ERROR)
            break;

        cout << "You: " << message << endl;
    }

    shutdown(clientSocket, SD_SEND);
    receiver.join();

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
