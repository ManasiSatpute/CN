
#include <iostream>
#include <string>
#include <vector>
#include <limits>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

int main()
{
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddr;

    WSAStartup(MAKEWORD(2, 2), &wsa);

    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    DWORD timeout = 2000;

    setsockopt(
        clientSocket, SOL_SOCKET, SO_RCVTIMEO,
        (const char*)&timeout, sizeof(timeout)
    );

    int n, windowSize;

    cout << "Enter number of frames: ";
    cin >> n;

    cout << "Enter window size: ";
    cin >> windowSize;

    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    vector<string> data(n);

    for (int i = 0; i < n; i++)
    {
        cout << "Enter data for frame " << i << ": ";
        getline(cin, data[i]);
    }

    int base = 0;
    int nextSeq = 0;

    while (base < n)
    {
        // Send frames within the window
        while (nextSeq < base + windowSize && nextSeq < n)
        {
            string frame = "DATA|" + to_string(nextSeq) +
                           "|" + data[nextSeq];

            sendto(
                clientSocket, frame.c_str(), (int)frame.length(), 0,
                (sockaddr*)&serverAddr, sizeof(serverAddr)
            );

            cout << "\nSending frame: " << nextSeq << endl;

            nextSeq++;
        }

        // Wait for cumulative ACK
        char buffer[1024];
        sockaddr_in fromAddr;
        int fromLen = sizeof(fromAddr);

        int bytes = recvfrom(
            clientSocket, buffer, sizeof(buffer), 0,
            (sockaddr*)&fromAddr, &fromLen
        );

        if (bytes == SOCKET_ERROR)
        {
            int error = WSAGetLastError();

            if (error == WSAETIMEDOUT ||
                error == WSAEWOULDBLOCK)
            {
                cout << "\nTimeout! Go-Back-N retransmission.\n";

                nextSeq = base;
                continue;
            }

            cout << "Error receiving ACK.\n";
            break;
        }

        string ack(buffer, bytes);

        cout << "ACK received: " << ack << endl;

        if (ack.find("ACK|") == 0)
        {
            int ackNum = stoi(ack.substr(4));

            if (ackNum > base && ackNum <= nextSeq)
            {
                base = ackNum;
                cout << "Window moved. Base = " << base << endl;
            }
        }
    }

    string quitMessage = "QUIT";

    sendto(
        clientSocket, quitMessage.c_str(),
        (int)quitMessage.length(), 0,
        (sockaddr*)&serverAddr, sizeof(serverAddr)
    );

    cout << "\nAll frames transmitted successfully.\n";

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
