
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket;
    sockaddr_in serverAddr{};

    // Create socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    // Configure server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server!\n";

    // Enter binary data
    string bits;
    cout << "Enter binary sequence: ";
    cin >> bits;

    // Validate input
    bool valid = true;

    for (char bit : bits) {
        if (bit != '0' && bit != '1') {
            valid = false;
            break;
        }
    }

    if (!valid) {
        cout << "Invalid binary input!\n";
    }
    else {
        // Send data
        int sent = 0;

        while (sent < (int)bits.length()) {
            int result = send(clientSocket,
                              bits.c_str() + sent,
                              (int)bits.length() - sent, 0);

            if (result == SOCKET_ERROR) {
                cout << "Sending failed\n";
                break;
            }

            sent += result;
        }

        if (sent == (int)bits.length())
            cout << "Bits sent successfully!\n";
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
