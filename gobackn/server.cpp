
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

int main()
{
    WSADATA wsa;
    SOCKET serverSocket;
    sockaddr_in serverAddr, clientAddr;

    WSAStartup(MAKEWORD(2, 2), &wsa);

    serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));

    cout << "Go-Back-N Receiver Started...\n";

    int expectedSeq = 0;

    while (true)
    {
        char buffer[1024];
        int clientLen = sizeof(clientAddr);

        int bytes = recvfrom(
            serverSocket, buffer, sizeof(buffer), 0,
            (sockaddr*)&clientAddr, &clientLen
        );

        if (bytes == SOCKET_ERROR)
            break;

        string message(buffer, bytes);

        if (message == "QUIT")
            break;

        if (message.find("DATA|") != 0)
            continue;

        size_t pos = message.find('|');
        int seq = stoi(message.substr(pos + 1));

        cout << "\nFrame received: " << seq << endl;

        if (seq == expectedSeq)
        {
            cout << "Frame accepted.\n";
            expectedSeq++;
        }
        else
        {
            cout << "Out of order frame. Discarded.\n";
        }

        // Cumulative ACK: next expected sequence number
        string ack = "ACK|" + to_string(expectedSeq);

        sendto(
            serverSocket, ack.c_str(), (int)ack.length(), 0,
            (sockaddr*)&clientAddr, clientLen
        );

        cout << "Acknowledgement sent: " << ack << endl;
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
