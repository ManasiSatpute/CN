
#include <iostream>
#include <string>
#include <cmath>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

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

    // Receive Hamming code
    char buffer[1024] = {0};
    int received = recv(clientSocket, buffer,
                        sizeof(buffer) - 1, 0);

    if (received > 0) {
        buffer[received] = '\0';

        string code = buffer;

        cout << "\nReceived Hamming Code: " << code << endl;

        int n = code.length();
        bool valid = true;

        for (char bit : code) {
            if (bit != '0' && bit != '1')
                valid = false;
        }

        if (!valid) {
            cout << "Invalid binary data!\n";
        }
        else {
            int syndrome = 0;

            // Calculate parity checks
            for (int p = 1; p <= n; p *= 2) {
                int parity = 0;

                for (int i = 1; i <= n; i++) {
                    if (i & p) {
                        parity ^= (code[i - 1] - '0');
                    }
                }

                if (parity == 1)
                    syndrome += p;
            }

            cout << "Syndrome: " << syndrome << endl;

            // Detect and correct error
            if (syndrome == 0) {
                cout << "No error detected!\n";
            }
            else if (syndrome <= n) {
                cout << "Error at position: "
                     << syndrome << endl;

                // Correct bit
                code[syndrome - 1] =
                    (code[syndrome - 1] == '0') ? '1' : '0';

                cout << "Corrected Code: " << code << endl;
            }
            else {
                cout << "Invalid syndrome. Error cannot be corrected.\n";
            }

            // Extract original data
            cout << "Original Data: ";

            for (int i = 1; i <= n; i++) {
                if ((i & (i - 1)) != 0)
                    cout << code[i - 1];
            }

            cout << endl;
        }
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
