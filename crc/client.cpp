
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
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

    string data, key;

    cout << "Enter data bits: ";
    cin >> data;

    cout << "Enter generator polynomial: ";
    cin >> key;

    // Validate binary input
    bool valid = true;

    for (char bit : data + key) {
        if (bit != '0' && bit != '1')
            valid = false;
    }

    if (!valid || key.length() < 2 ||
        data.empty() || key[0] != '1' ||
        key.back() != '1' ||
        data.length() < key.length()) {
        cout << "Invalid input!\n";
    }
    else {
        // Append zeros
        string appended = data +
                          string(key.length() - 1, '0');

        // Calculate CRC
        string crc = divideCRC(appended, key);

        // Create transmitted frame
        string frame = data + crc;

        cout << "\nCRC Bits: " << crc;
        cout << "\nTransmitted Frame: " << frame << endl;

        // Send frame and generator
        string message = frame + " " + key;

        int sent = 0;

        while (sent < (int)message.length()) {
            int result = send(clientSocket,
                              message.c_str() + sent,
                              (int)message.length() - sent, 0);

            if (result == SOCKET_ERROR) {
                cout << "Sending failed\n";
                break;
            }

            sent += result;
        }

        if (sent == (int)message.length())
            cout << "Data sent successfully!\n";
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
