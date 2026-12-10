
#include &lt;iostream&gt;
#include &lt;fstream&gt;
#include &lt;string&gt;
#include &lt;cstring&gt;
#include &lt;cstdint&gt;
#include &lt;winsock2.h&gt;
#include &lt;ws2tcpip.h&gt;

using namespace std;

bool recvAll(SOCKET s, char* data, int size)
{
    int total = 0;

    while (total &lt; size)
    {
        int n = recv(s, data + total, size - total, 0);

        if (n &lt;= 0)
            return false;

        total += n;
    }

    return true;
}

bool sendAll(SOCKET s, const char* data, int size)
{
    int total = 0;

    while (total &lt; size)
    {
        int n = send(s, data + total, size - total, 0);

        if (n &lt;= 0)
            return false;

        total += n;
    }

    return true;
}

bool receiveString(SOCKET s, string &value)
{
    uint32_t length;

    if (!recvAll(s, (char*)&length, sizeof(length)))
        return false;

    length = ntohl(length);

    if (length == 0 || length &gt; 1024)
        return false;

    value.resize(length);

    return recvAll(s, &value[0], length);
}

bool receiveFileSize(SOCKET s, uint64_t &size)
{
    uint32_t parts[2];

    if (!recvAll(s, (char*)parts, sizeof(parts)))
        return false;

    size = ((uint64_t)ntohl(parts[0]) &lt;&lt; 32)
           | ntohl(parts[1]);

    return true;
}

bool validMediaFile(string name)
{
    size_t dot = name.find_last_of('.');

    if (dot == string::npos)
        return false;

    string ext = name.substr(dot);

    for (char &c : ext)
        c = tolower((unsigned char)c);

    string audio[] = {".mp3", ".wav", ".aac", ".m4a"};
    string video[] = {".mp4", ".avi", ".mkv", ".mov"};

    for (string e : audio)
        if (ext == e) return true;

    for (string e : video)
        if (ext == e) return true;

    return false;
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));

    listen(serverSocket, 5);

    cout &lt;&lt; "Server waiting for client..." &lt;&lt; endl;

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET)
    {
        cout &lt;&lt; "Client connection failed." &lt;&lt; endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout &lt;&lt; "Client connected!" &lt;&lt; endl;

    string filename;
    uint64_t fileSize;

    if (!receiveString(clientSocket, filename) ||
        !receiveFileSize(clientSocket, fileSize))
    {
        cout &lt;&lt; "Error receiving file information." &lt;&lt; endl;
    }
    else if (!validMediaFile(filename))
    {
        cout &lt;&lt; "Unsupported file type." &lt;&lt; endl;
    }
    else
    {
        // Save only the filename, not a client-supplied path.
        string outputName = "received_" + filename;

        ofstream file(outputName, ios::binary);

        if (!file)
        {
            cout &lt;&lt; "Cannot create output file." &lt;&lt; endl;
        }
        else
        {
            char buffer[4096];
            uint64_t remaining = fileSize;
            bool success = true;

            while (remaining &gt; 0)
            {
                int chunk = (remaining &gt; sizeof(buffer))
                            ? sizeof(buffer)
                            : (int)remaining;

                if (!recvAll(clientSocket, buffer, chunk))
                {
                    success = false;
                    break;
                }

                file.write(buffer, chunk);
                remaining -= chunk;
            }

            file.close();

            if (success)
                cout &lt;&lt; "File received successfully: "
                     &lt;&lt; outputName &lt;&lt; endl;
            else
            {
                remove(outputName.c_str());
                cout &lt;&lt; "File transfer failed." &lt;&lt; endl;
            }
        }
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
