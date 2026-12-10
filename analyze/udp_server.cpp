
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in addr{}, clientAddr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8081);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(server, (sockaddr*)&addr, sizeof(addr));

    cout << "UDP Server waiting..." << endl;

    int len = sizeof(clientAddr);
    char buffer[1024];

    int n = recvfrom(server, buffer, sizeof(buffer), 0,
                     (sockaddr*)&clientAddr, &len);

    if (n > 0)
    {
        buffer[n] = '\0';
        cout << "Client says: " << buffer << endl;

        string reply = "UDP message received";

        sendto(server, reply.c_str(), reply.size(), 0,
               (sockaddr*)&clientAddr, len);
    }

    closesocket(server);
    WSACleanup();

    return 0;
}
