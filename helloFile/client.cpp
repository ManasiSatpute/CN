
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

// Send a string with its length
bool sendString(SOCKET s, const string& str)
{
    uint32_t length = htonl((uint32_t)str.size());

    return sendAll(s, (char*)&length, 4) &&
           sendAll(s, str.c_str(), (int)str.size());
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

// Send a 64-bit file size in network byte order
bool sendSize(SOCKET s, uint64_t size)
{
    unsigned char bytes[8];

    for (int i = 7; i >= 0; i--)
    {
        bytes[i] = (unsigned char)(size & 255);
        size >>= 8;
    }

    return sendAll(s, (char*)bytes, 8);
}

int main()
{
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddr;

    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);

    // Use server's IP address
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout << "Connection failed.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server!\n";

    // Send Hello message
    sendString(clientSocket, "Hello from Client!");

    cout << "Hello message sent.\n";

    // Receive Hello from server
    string message;

    if (!recvString(clientSocket, message))
    {
        cout << "Failed to receive greeting.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Server says: " << message << endl;

    // Enter file path
    string filename;

    cout << "\nEnter file path to send: ";
    getline(cin, filename);

    ifstream inFile(filename, ios::binary | ios::ate);

    if (!inFile)
    {
        cout << "File not found.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Get file size
    uint64_t fileSize = (uint64_t)inFile.tellg();

    inFile.seekg(0, ios::beg);

    // Extract filename
    size_t pos = filename.find_last_of("/\\");

    string shortName = (pos == string::npos)
                       ? filename
                       : filename.substr(pos + 1);

    // Send filename and file size
    if (!sendString(clientSocket, shortName) ||
        !sendSize(clientSocket, fileSize))
    {
        cout << "Failed to send file information.\n";
        inFile.close();
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nSending file: " << shortName << endl;
    cout << "File size: " << fileSize << " bytes\n";

    char buffer[1024];
    uint64_t sent = 0;

    while (inFile && sent < fileSize)
    {
        int chunk = (int)min((uint64_t)sizeof(buffer),
                             fileSize - sent);

        inFile.read(buffer, chunk);

        int bytesRead = (int)inFile.gcount();

        if (bytesRead <= 0 ||
            !sendAll(clientSocket, buffer, bytesRead))
        {
            cout << "File transfer failed.\n";
            inFile.close();
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        sent += bytesRead;
    }

    inFile.close();

    cout << "File sent successfully!\n";

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
