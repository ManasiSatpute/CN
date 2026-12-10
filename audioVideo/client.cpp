
#include &lt;iostream&gt;
#include &lt;fstream&gt;
#include &lt;string&gt;
#include &lt;cstring&gt;
#include &lt;cstdint&gt;
#include &lt;winsock2.h&gt;
#include &lt;ws2tcpip.h&gt;

using namespace std;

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

bool sendString(SOCKET s, const string &value)
{
    uint32_t length = htonl((uint32_t)value.size());

    return sendAll(s, (char*)&length, sizeof(length)) &&
           sendAll(s, value.data(), (int)value.size());
}

bool sendFileSize(SOCKET s, uint64_t size)
{
    uint32_t parts[2];

    parts[0] = htonl((uint32_t)(size &gt;&gt; 32));
    parts[1] = htonl((uint32_t)(size &amp; 0xFFFFFFFF));

    return sendAll(s, (char*)parts, sizeof(parts));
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

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);

    // Use the server PC's IP address for a different computer.
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout &lt;&lt; "Connection failed. Start the server first."
             &lt;&lt; endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout &lt;&lt; "Connected to server!" &lt;&lt; endl;

    string path;
    cout &lt;&lt; "Enter audio/video file path: ";
    getline(cin, path);

    // Extract filename from the path.
    size_t pos = path.find_last_of("/\\");
    string filename = (pos == string::npos)
                      ? path : path.substr(pos + 1);

    if (!validMediaFile(filename))
    {
        cout &lt;&lt; "Enter a supported audio or video file."
             &lt;&lt; endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    ifstream file(path, ios::binary | ios::ate);

    if (!file)
    {
        cout &lt;&lt; "Cannot open file." &lt;&lt; endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    uint64_t fileSize = (uint64_t)file.tellg();
    file.seekg(0, ios::beg);

    // Send filename and file size.
    if (!sendString(clientSocket, filename) ||
        !sendFileSize(clientSocket, fileSize))
    {
        cout &lt;&lt; "Error sending file information." &lt;&lt; endl;
        file.close();
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    char buffer[4096];
    bool success = true;

    // Send file data in chunks.
    while (file.read(buffer, sizeof(buffer)) || file.gcount() &gt; 0)
    {
        int bytesRead = (int)file.gcount();

        if (!sendAll(clientSocket, buffer, bytesRead))
        {
            success = false;
            break;
        }
    }

    file.close();

    if (success)
        cout &lt;&lt; "File sent successfully!" &lt;&lt; endl;
    else
        cout &lt;&lt; "File transfer failed." &lt;&lt; endl;

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
