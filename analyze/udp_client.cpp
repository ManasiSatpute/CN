
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET client = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8081);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    string message = "Hello from UDP Client";

    sendto(client, message.c_str(), message.size(), 0,
           (sockaddr*)&addr, sizeof(addr));

    char buffer[1024];
    int len = sizeof(addr);

    int n = recvfrom(client, buffer, sizeof(buffer), 0,
                     (sockaddr*)&addr, &len);

    if (n > 0)
    {
        buffer[n] = '\0';
        cout << "Server says: " << buffer << endl;
    }

    closesocket(client);
    WSACleanup();

    return 0;
}
