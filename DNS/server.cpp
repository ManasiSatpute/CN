
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    int choice;
    cout << "DNS LOOKUP\n";
    cout << "1. Domain Name to IP Address\n";
    cout << "2. IP Address to Domain Name\n";
    cout << "Enter choice: ";
    cin >> choice;

    if (choice == 1)
    {
        // Forward DNS Lookup
        char domain[100];

        cout << "Enter domain name: ";
        cin >> domain;

        addrinfo hints = {};
        addrinfo *result = NULL;

        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;

        int status = getaddrinfo(domain, NULL, &hints, &result);

        if (status != 0)
        {
            cout << "DNS lookup failed!\n";
        }
        else
        {
            cout << "IP Address(es):\n";

            for (addrinfo *p = result; p != NULL; p = p->ai_next)
            {
                char ip[INET_ADDRSTRLEN];

                sockaddr_in *addr =
                    (sockaddr_in *)p->ai_addr;

                inet_ntop(AF_INET, &addr->sin_addr,
                          ip, sizeof(ip));

                cout << ip << endl;
            }

            freeaddrinfo(result);
        }
    }
    else if (choice == 2)
    {
        // Reverse DNS Lookup
        char ip[INET_ADDRSTRLEN];

        cout << "Enter IP address: ";
        cin >> ip;

        sockaddr_in address = {};
        address.sin_family = AF_INET;

        if (inet_pton(AF_INET, ip, &address.sin_addr) != 1)
        {
            cout << "Invalid IP address!\n";
        }
        else
        {
            char hostname[NI_MAXHOST];

            int status = getnameinfo(
                (sockaddr *)&address,
                sizeof(address),
                hostname,
                sizeof(hostname),
                NULL,
                0,
                NI_NAMEREQD
            );

            if (status == 0)
            {
                cout << "Domain Name: " << hostname << endl;
            }
            else
            {
                cout << "Reverse DNS lookup failed!\n";
                cout << "No hostname found for this IP.\n";
            }
        }
    }
    else
    {
        cout << "Invalid choice!\n";
    }

    WSACleanup();

    return 0;
}
