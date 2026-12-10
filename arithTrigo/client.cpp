
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

int main()
{
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddr;

    WSAStartup(MAKEWORD(2, 2), &wsa);

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);

    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout << "Connection failed!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to Calculator Server!\n";

    while (true)
    {
        int choice;

        cout << "\n===== CALCULATOR MENU =====\n";
        cout << "1. Arithmetic Calculator\n";
        cout << "2. Trigonometry Calculator\n";
        cout << "3. Exit\n";

        cout << "Enter choice: ";
        cin >> choice;

        if (choice == 3)
            break;

        string message;

        if (choice == 1)
        {
            double a, b;
            char op;

            cout << "\nEnter first number: ";
            cin >> a;

            cout << "Enter operator (+, -, *, /): ";
            cin >> op;

            cout << "Enter second number: ";
            cin >> b;

            message = "1 " + to_string(a) + " " +
                      op + " " + to_string(b);
        }

        else if (choice == 2)
        {
            string operation;
            double degree;

            cout << "\nOperations: sin, cos, tan, cosec, sec, cot\n";

            cout << "Enter operation: ";
            cin >> operation;

            cout << "Enter angle in degrees: ";
            cin >> degree;

            message = "2 " + operation + " " +
                      to_string(degree);
        }

        else
        {
            cout << "Invalid choice!\n";
            continue;
        }

        // Send request to server
        send(clientSocket, message.c_str(),
             (int)message.length(), 0);

        // Receive result
        char buffer[1024] = {0};

        int bytes = recv(clientSocket, buffer,
                         sizeof(buffer) - 1, 0);

        if (bytes <= 0)
        {
            cout << "Server disconnected.\n";
            break;
        }

        buffer[bytes] = '\0';

        cout << "\nServer Response: " << buffer << endl;
    }

    closesocket(clientSocket);
    WSACleanup();

    cout << "Client disconnected.\n";

    return 0;
}
