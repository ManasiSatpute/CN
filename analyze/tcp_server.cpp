
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(server, (sockaddr*)&addr, sizeof(addr));
    listen(server, 5);

    cout << "TCP Server waiting..." << endl;

    SOCKET client = accept(server, NULL, NULL);

    char buffer[1024];

    int n = recv(client, buffer, sizeof(buffer), 0);

    if (n > 0)
    {
        buffer[n] = '\0';
        cout << "Client says: " << buffer << endl;

        string reply = "TCP message received";
        send(client, reply.c_str(), reply.size(), 0);
    }

    closesocket(client);
    closesocket(server);
    WSACleanup();

    return 0;
}
