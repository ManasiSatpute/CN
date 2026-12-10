
#include <iostream>
#include <string>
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

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    // Create UDP socket
    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    // Configure server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    // Set ACK waiting time to 2 seconds
    DWORD timeout = 2000;

    setsockopt(
        clientSocket,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (const char*)&timeout,
        sizeof(timeout)
    );

    int n;

    cout << "Enter number of frames: ";
    cin >> n;

    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    int seq = 0;

    for (int i = 0; i < n; i++)
    {
        string data;

        cout << "\nEnter data for frame " << i + 1 << ": ";
        getline(cin, data);

        string frame = "DATA|" + to_string(seq) + "|" + data;

        while (true)
        {
            // Send frame
            sendto(
                clientSocket,
                frame.c_str(),
                (int)frame.length(),
                0,
                (sockaddr*)&serverAddr,
                sizeof(serverAddr)
            );

            cout << "\nSending frame: " << frame << endl;

            // Wait for ACK
            char buffer[1024];
            sockaddr_in fromAddr;
            int fromLen = sizeof(fromAddr);

            int bytesReceived = recvfrom(
                clientSocket,
                buffer,
                sizeof(buffer),
                0,
                (sockaddr*)&fromAddr,
                &fromLen
            );

            if (bytesReceived == SOCKET_ERROR)
            {
                int error = WSAGetLastError();

                if (error == WSAETIMEDOUT ||
                    error == WSAEWOULDBLOCK)
                {
                    cout << "ACK not received. Timeout!\n";
                    cout << "Retransmitting the same frame...\n";
                    continue;
                }

                cout << "Error receiving ACK.\n";
                closesocket(clientSocket);
                WSACleanup();
                return 1;
            }

            string ack(buffer, bytesReceived);

            cout << "ACK received: " << ack << endl;

            // Correct ACK means the receiver expects the next sequence
            if (ack == "ACK|" + to_string(1 - seq))
            {
                cout << "Frame successfully acknowledged.\n";

                // Alternate sequence number: 0 to 1 or 1 to 0
                seq = 1 - seq;
                break;
            }
            else
            {
                cout << "Incorrect ACK. Retransmitting frame...\n";
            }
        }
    }

    // Inform server that transmission is complete
    string quitMessage = "QUIT";

    sendto(
        clientSocket,
        quitMessage.c_str(),
        (int)quitMessage.length(),
        0,
        (sockaddr*)&serverAddr,
        sizeof(serverAddr)
    );

    cout << "\nAll frames transmitted successfully.\n";

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
