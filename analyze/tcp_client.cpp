
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET client = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    connect(client, (sockaddr*)&addr, sizeof(addr));

    string message = "Hello from TCP Client";

    send(client, message.c_str(), message.size(), 0);

    char buffer[1024];
    int n = recv(client, buffer, sizeof(buffer), 0);

    if (n > 0)
    {
        buffer[n] = '\0';
        cout << "Server says: " << buffer << endl;
    }

    closesocket(client);
    WSACleanup();

    return 0;
}
