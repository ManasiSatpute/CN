
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

string divideCRC(string data, string key) {
    string temp = data;

    for (int i = 0; i <= (int)data.length() - (int)key.length(); i++) {
        if (temp[i] == '1') {
            for (int j = 0; j < (int)key.length(); j++) {
                temp[i + j] =
                    (temp[i + j] == key[j]) ? '0' : '1';
            }
        }
    }

    return temp.substr(data.length() - key.length() + 1);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddr{};

    // Create socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    // Configure address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // Bind
    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen
    listen(serverSocket, 5);
    cout << "Server waiting for client...\n";

    // Accept
    clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Connection failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!\n";

    // Receive data
    char buffer[1024] = {0};
    int received = recv(clientSocket, buffer,
                        sizeof(buffer) - 1, 0);

    if (received > 0) {
        buffer[received] = '\0';

        string message = buffer;
        size_t pos = message.find(' ');

        if (pos == string::npos) {
            cout << "Invalid data received\n";
        }
        else {
            string frame = message.substr(0, pos);
            string key = message.substr(pos + 1);

            cout << "\nReceived Data Frame: " << frame;
            cout << "\nGenerator Polynomial: " << key;

            string remainder = divideCRC(frame, key);

            cout << "\nCRC Remainder: " << remainder;

            bool error = false;

            for (char bit : remainder) {
                if (bit == '1') {
                    error = true;
                    break;
                }
            }

            if (error)
                cout << "\nError detected in received data!\n";
            else
                cout << "\nNo error detected. Data is valid!\n";
        }
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
