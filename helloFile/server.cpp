
#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

// Send all bytes
bool sendAll(SOCKET s, const char* data, int length)
{
    int total = 0;

    while (total < length)
    {
        int n = send(s, data + total, length - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

// Receive all bytes
bool recvAll(SOCKET s, char* data, int length)
{
    int total = 0;

    while (total < length)
    {
        int n = recv(s, data + total, length - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

// Receive a string with its length
bool recvString(SOCKET s, string& str)
{
    uint32_t netLength;

    if (!recvAll(s, (char*)&netLength, 4))
        return false;

    uint32_t length = ntohl(netLength);

    if (length > 10000)
        return false;

    str.resize(length);

    return length == 0 ||
           recvAll(s, &str[0], (int)length);
}

// Send a string with its length
bool sendString(SOCKET s, const string& str)
{
    uint32_t length = htonl((uint32_t)str.size());

    return sendAll(s, (char*)&length, 4) &&
           sendAll(s, str.c_str(), (int)str.size());
}

// Receive a 64-bit file size in network byte order
bool recvSize(SOCKET s, uint64_t& size)
{
    unsigned char bytes[8];

    if (!recvAll(s, (char*)bytes, 8))
        return false;

    size = 0;

    for (int i = 0; i < 8; i++)
        size = (size << 8) | bytes[i];

    return true;
}

int main()
{
    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddr;

    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // Bind
    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout << "Bind failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen
    listen(serverSocket, 1);

    cout << "Server waiting for client...\n";

    // Accept connection
    clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Accept failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!\n";

    // Receive Hello from client
    string message;

    if (!recvString(clientSocket, message))
    {
        cout << "Failed to receive greeting.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client says: " << message << endl;

    // Send Hello to client
    sendString(clientSocket, "Hello from Server!");

    cout << "Hello message sent.\n";

    // Receive filename
    string filename;

    if (!recvString(clientSocket, filename))
    {
        cout << "Failed to receive filename.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Keep only the filename, not the client's directory path
    size_t pos = filename.find_last_of("/\\");

    if (pos != string::npos)
        filename = filename.substr(pos + 1);

    if (filename.empty())
        filename = "received_file";

    // Receive file size
    uint64_t fileSize;

    if (!recvSize(clientSocket, fileSize))
    {
        cout << "Failed to receive file size.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Receiving file: " << filename << endl;
    cout << "File size: " << fileSize << " bytes\n";

    ofstream outFile("received_" + filename, ios::binary);

    if (!outFile)
    {
        cout << "Cannot create output file.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    char buffer[1024];
    uint64_t received = 0;

    while (received < fileSize)
    {
        int chunk = (int)min((uint64_t)sizeof(buffer),
                             fileSize - received);

        if (!recvAll(clientSocket, buffer, chunk))
        {
            cout << "File transfer interrupted.\n";
            outFile.close();
            closesocket(clientSocket);
            closesocket(serverSocket);
            WSACleanup();
            return 1;
        }

        outFile.write(buffer, chunk);
        received += chunk;
    }

    outFile.close();

    cout << "File received successfully!\n";
    cout << "Saved as: received_" << filename << endl;

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
