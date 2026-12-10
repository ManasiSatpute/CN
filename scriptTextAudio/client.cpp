
#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

const int PORT = 8080;
const int CHUNK_SIZE = 1000;
const int MAX_RETRIES = 10;

bool validFile(string name)
{
    size_t dot = name.find_last_of('.');

    if (dot == string::npos)
        return false;

    string ext = name.substr(dot);

    for (char &c : ext)
        c = tolower((unsigned char)c);

    string allowed[] = {
        // Script files
        ".py", ".cpp", ".c", ".java", ".js",

        // Text files
        ".txt",

        // Audio files
        ".mp3", ".wav", ".aac", ".m4a",

        // Video files
        ".mp4", ".avi", ".mkv", ".mov"
    };

    for (string e : allowed)
        if (ext == e)
            return true;

    return false;
}

bool sendPacket(SOCKET s, sockaddr_in &server,
                const string &packet)
{
    int result = sendto(s, packet.data(), (int)packet.size(),
                        0, (sockaddr*)&server, sizeof(server));

    return result == (int)packet.size();
}

bool waitForResponse(SOCKET s, const string &expected)
{
    char buffer[1200];

    for (int attempt = 0; attempt < MAX_RETRIES; attempt++)
    {
        int n = recv(s, buffer, sizeof(buffer), 0);

        if (n > 0)
        {
            string response(buffer, n);

            if (response == expected)
                return true;
        }

        else
        {
            // Timeout or receive error.
            return false;
        }
    }

    return false;
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    // Set receive timeout to 1500 milliseconds.
    DWORD timeout = 1500;

    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
               (char*)&timeout, sizeof(timeout));

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);

    // Replace this IP with the server PC's IPv4 address
    // when using two different computers.
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    string path;

    cout << "Enter file path: ";
    getline(cin, path);

    size_t pos = path.find_last_of("/\\");
    string filename = (pos == string::npos)
                      ? path : path.substr(pos + 1);

    if (!validFile(filename))
    {
        cout << "Unsupported file type." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    ifstream file(path, ios::binary | ios::ate);

    if (!file)
    {
        cout << "Cannot open file." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    unsigned long long fileSize =
        (unsigned long long)file.tellg();

    file.seekg(0, ios::beg);

    // Send filename and file size.
    string metadata = "META|" + filename + "|" +
                      to_string(fileSize);

    bool acknowledged = false;

    for (int i = 0; i < MAX_RETRIES; i++)
    {
        if (!sendPacket(clientSocket, serverAddr, metadata))
            continue;

        if (waitForResponse(clientSocket, "META_ACK"))
        {
            acknowledged = true;
            break;
        }
    }

    if (!acknowledged)
    {
        cout << "Server did not acknowledge file information."
             << endl;

        file.close();
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "File information sent." << endl;

    char buffer[CHUNK_SIZE];
    unsigned int seq = 0;

    // Send file in chunks using Stop-and-Wait.
    while (file.read(buffer, CHUNK_SIZE) || file.gcount() > 0)
    {
        int bytesRead = (int)file.gcount();

        string packet = "DATA|" + to_string(seq) + "|";
        packet.append(buffer, bytesRead);

        bool ackReceived = false;

        for (int attempt = 0; attempt < MAX_RETRIES; attempt++)
        {
            if (!sendPacket(clientSocket, serverAddr, packet))
                continue;

            string expected = "ACK|" + to_string(seq);

            if (waitForResponse(clientSocket, expected))
            {
                ackReceived = true;
                break;
            }
        }

        if (!ackReceived)
        {
            cout << "Packet " << seq
                 << " failed after retries." << endl;

            file.close();
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        cout << "Sent packet: " << seq << endl;
        seq++;
    }

    file.close();

    // Tell the receiver that all packets have been sent.
    string endPacket = "END|" + to_string(seq);

    bool completed = false;

    for (int attempt = 0; attempt < MAX_RETRIES; attempt++)
    {
        if (!sendPacket(clientSocket, serverAddr, endPacket))
            continue;

        if (waitForResponse(clientSocket, "DONE"))
        {
            completed = true;
            break;
        }
    }

    if (completed)
        cout << "File transferred successfully!" << endl;
    else
        cout << "Final confirmation not received." << endl;

    closesocket(clientSocket);
    WSACleanup();

    return completed ? 0 : 1;
}
