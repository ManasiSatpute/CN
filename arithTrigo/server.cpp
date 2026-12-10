
#include <iostream>
#include <string>
#include <sstream>
#include <cmath>
#include <iomanip>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const double PI = 3.14159265358979323846;

int main()
{
    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddr;

    WSAStartup(MAKEWORD(2, 2), &wsa);

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));

    listen(serverSocket, 1);

    cout << "Calculator Server Started...\n";

    clientSocket = accept(serverSocket, NULL, NULL);

    cout << "Client Connected!\n";

    char buffer[1024];

    while (true)
    {
        int bytes = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

        if (bytes <= 0)
            break;

        buffer[bytes] = '\0';

        stringstream ss(buffer);

        int choice;
        ss >> choice;

        string response;

        if (choice == 1)
        {
            // Arithmetic Calculator
            double a, b, result;
            char op;

            ss >> a >> op >> b;

            cout << "Arithmetic Request: "
                 << a << " " << op << " " << b << endl;

            switch (op)
            {
                case '+':
                    result = a + b;
                    break;

                case '-':
                    result = a - b;
                    break;

                case '*':
                    result = a * b;
                    break;

                case '/':
                    if (b == 0)
                    {
                        response = "Division by zero!";
                        break;
                    }
                    result = a / b;
                    break;

                default:
                    response = "Invalid operator";
            }

            if (response.empty())
                response = "Result = " + to_string(result);
        }

        else if (choice == 2)
        {
            // Trigonometry Calculator
            string operation;
            double degree, radian, result;

            ss >> operation >> degree;

            radian = degree * PI / 180.0;

            cout << "Trigonometry Request: "
                 << operation << " " << degree << endl;

            if (operation == "sin")
                result = sin(radian);

            else if (operation == "cos")
                result = cos(radian);

            else if (operation == "tan")
            {
                if (fabs(cos(radian)) < 1e-10)
                {
                    response = "Tangent is undefined";
                }
                else
                    result = tan(radian);
            }

            else if (operation == "cosec")
            {
                if (fabs(sin(radian)) < 1e-10)
                    response = "Cosecant is undefined";
                else
                    result = 1.0 / sin(radian);
            }

            else if (operation == "sec")
            {
                if (fabs(cos(radian)) < 1e-10)
                    response = "Secant is undefined";
                else
                    result = 1.0 / cos(radian);
            }

            else if (operation == "cot")
            {
                if (fabs(sin(radian)) < 1e-10)
                    response = "Cotangent is undefined";
                else
                    result = cos(radian) / sin(radian);
            }

            else
                response = "Invalid operation";

            if (response.empty())
            {
                stringstream output;
                output << fixed << setprecision(4);
                output << operation << "(" << degree
                       << ") = " << result;

                response = output.str();
            }
        }

        else
        {
            response = "Invalid calculator choice";
        }

        send(clientSocket, response.c_str(),
             (int)response.length(), 0);

        cout << "Response: " << response << endl;
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
