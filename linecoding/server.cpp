
#include <iostream>
#include <string>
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

    // Configure server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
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

    // Accept connection
    clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Connection failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!\n";

    // Receive bits
    char buffer[1024] = {0};

    int bytesReceived = recv(clientSocket, buffer,
                             sizeof(buffer) - 1, 0);

    if (bytesReceived > 0) {
        buffer[bytesReceived] = '\0';
        string bits = buffer;

        cout << "\nReceived Bits: " << bits << endl;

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
            // Unipolar NRZ
            cout << "\nUnipolar NRZ: ";
            for (char bit : bits)
                cout << (bit == '1' ? "+V " : "0 ");

            // Polar NRZ-L
            cout << "\nPolar NRZ-L: ";
            for (char bit : bits)
                cout << (bit == '1' ? "-V " : "+V ");

            // Polar NRZ-I
            cout << "\nPolar NRZ-I: ";
            int level = 1;
            for (char bit : bits) {
                if (bit == '1')
                    level = -level;
                cout << (level == 1 ? "+V " : "-V ");
            }

            // Manchester
            cout << "\nManchester: ";
            for (char bit : bits) {
                if (bit == '1')
                    cout << "LH ";
                else
                    cout << "HL ";
            }

            // Differential Manchester
            cout << "\nDifferential Manchester: ";
            level = 1;
            for (char bit : bits) {
                if (bit == '0')
                    level = -level;

                cout << (level == 1 ? "H" : "L");

                level = -level;

                cout << (level == 1 ? "H " : "L ");
            }

            cout << endl;
        }
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
