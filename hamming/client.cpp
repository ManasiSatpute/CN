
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

    // Configure server
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    // Connect
    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server!\n";

    string data;

    cout << "Enter data bits: ";
    cin >> data;

    // Validate input
    bool valid = true;

    for (char bit : data) {
        if (bit != '0' && bit != '1')
            valid = false;
    }

    if (!valid || data.empty()) {
        cout << "Invalid binary input!\n";
    }
    else {
        int m = data.length();
        int r = 0;

        // Calculate number of parity bits
        while ((1 << r) < m + r + 1)
            r++;

        int n = m + r;

        string code(n, '0');

        // Place data bits
        int j = 0;

        for (int i = 1; i <= n; i++) {
            if ((i & (i - 1)) != 0) {
                code[i - 1] = data[j++];
            }
        }

        // Calculate parity bits
        for (int p = 1; p <= n; p *= 2) {
            int parity = 0;

            for (int i = 1; i <= n; i++) {
                if ((i & p) && i != p) {
                    parity ^= (code[i - 1] - '0');
                }
            }

            code[p - 1] = parity + '0';
        }

        cout << "\nHamming Code: " << code << endl;

        // Send code
        int sent = 0;

        while (sent < (int)code.length()) {
            int result = send(clientSocket,
                              code.c_str() + sent,
                              (int)code.length() - sent, 0);

            if (result == SOCKET_ERROR) {
                cout << "Sending failed\n";
                break;
            }

            sent += result;
        }

        if (sent == (int)code.length())
            cout << "Hamming code sent successfully!\n";
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
