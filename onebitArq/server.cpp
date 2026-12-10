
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

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    // Create UDP socket
    serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    // Configure server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout << "Bind failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "One Bit ARQ Receiver is running...\n";

    int expectedSeq = 0;

    // Change to false for normal operation.
    // Keep true to demonstrate retransmission due to ACK loss.
    bool simulateAckLoss = true;
    bool ackDropped = false;

    while (true)
    {
        char buffer[1024];

        int clientLen = sizeof(clientAddr);

        int bytesReceived = recvfrom(
            serverSocket,
            buffer,
            sizeof(buffer),
            0,
            (sockaddr*)&clientAddr,
            &clientLen
        );

        if (bytesReceived == SOCKET_ERROR)
        {
            cout << "Receive failed.\n";
            break;
        }

        string message(buffer, bytesReceived);

        if (message == "QUIT")
        {
            cout << "\nClient disconnected.\n";
            break;
        }

        // Check whether the message is a data frame
        if (message.find("DATA|") != 0)
        {
            cout << "Invalid frame received.\n";
            continue;
        }

        size_t p1 = message.find('|');
        size_t p2 = message.find('|', p1 + 1);

        if (p2 == string::npos)
        {
            cout << "Invalid frame format.\n";
            continue;
        }

        int receivedSeq = stoi(message.substr(p1 + 1, p2 - p1 - 1));
        string data = message.substr(p2 + 1);

        cout << "\nFrame received: " << message << endl;
        cout << "Sequence number: " << receivedSeq << endl;

        if (receivedSeq == expectedSeq)
        {
            cout << "New frame accepted.\n";
            cout << "Data: " << data << endl;

            // Change expected sequence number
            expectedSeq = 1 - expectedSeq;
        }
        else
        {
            cout << "Duplicate frame received. Discarding data.\n";
        }

        // ACK contains the next expected sequence number
        string ack = "ACK|" + to_string(expectedSeq);

        // Simulate loss of the first ACK
        if (simulateAckLoss && !ackDropped)
        {
            cout << "Simulating ACK loss. ACK not sent.\n";
            ackDropped = true;
            continue;
        }

        sendto(
            serverSocket,
            ack.c_str(),
            (int)ack.length(),
            0,
            (sockaddr*)&clientAddr,
            clientLen
        );

        cout << "Acknowledgement sent: " << ack << endl;
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
