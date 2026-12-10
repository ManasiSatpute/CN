
#include <iostream>
#include <string>
#include <vector>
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

    cout << "Selective Repeat Receiver Started...\n";

    int totalFrames, windowSize;

    cout << "Enter total number of frames: ";
    cin >> totalFrames;

    cout << "Enter receiver window size: ";
    cin >> windowSize;

    vector<bool> received(totalFrames, false);

    int base = 0;

    while (base < totalFrames)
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

        if (message.find("DATA|") != 0)
            continue;

        size_t pos = message.find('|');
        size_t pos2 = message.find('|', pos + 1);

        if (pos2 == string::npos)
            continue;

        int seq = stoi(message.substr(pos + 1, pos2 - pos - 1));
        string data = message.substr(pos2 + 1);

        cout << "\nFrame received: " << seq << endl;

        if (seq >= base && seq < base + windowSize &&
            seq < totalFrames)
        {
            if (!received[seq])
            {
                received[seq] = true;
                cout << "Frame accepted and buffered.\n";
                cout << "Data: " << data << endl;
            }
            else
            {
                cout << "Duplicate frame received.\n";
            }

            string ack = "ACK|" + to_string(seq);

            sendto(
                serverSocket, ack.c_str(), (int)ack.length(), 0,
                (sockaddr*)&clientAddr, clientLen
            );

            cout << "ACK sent: " << ack << endl;

            while (base < totalFrames && received[base])
            {
                base++;
            }
        }
        else if (seq < base)
        {
            // Re-ACK an already accepted frame
            string ack = "ACK|" + to_string(seq);

            sendto(
                serverSocket, ack.c_str(), (int)ack.length(), 0,
                (sockaddr*)&clientAddr, clientLen
            );

            cout << "Duplicate old frame. ACK resent.\n";
        }
        else
        {
            cout << "Frame outside receiver window. Discarded.\n";
        }
    }

    cout << "\nAll frames received successfully.\n";

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
