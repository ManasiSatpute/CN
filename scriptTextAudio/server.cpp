
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

const int PORT = 8080;
const int BUFFER_SIZE = 1200;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout << "Bind failed." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "UDP server waiting for file..." << endl;

    char buffer[BUFFER_SIZE];
    sockaddr_in clientAddr{};
    int clientLen = sizeof(clientAddr);

    // Receive file information.
    int n = recvfrom(serverSocket, buffer, BUFFER_SIZE, 0,
                     (sockaddr*)&clientAddr, &clientLen);

    if (n <= 0)
    {
        cout << "Failed to receive file information." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string metadata(buffer, n);

    if (metadata.rfind("META|", 0) != 0)
    {
        cout << "Invalid file information." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    size_t separator = metadata.find('|', 5);

    if (separator == string::npos)
    {
        cout << "Invalid metadata format." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string filename = metadata.substr(5, separator - 5);
    unsigned long long fileSize;

    try
    {
        fileSize = stoull(metadata.substr(separator + 1));
    }
    catch (...)
    {
        cout << "Invalid file size." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Do not allow a client-supplied directory path.
    if (filename.empty() || filename == "." || filename == ".." ||
        filename.find_first_of("/\\|") != string::npos ||
        filename.find(':') != string::npos)
    {
        cout << "Invalid filename." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string outputName = "received_" + filename;

    ofstream file(outputName, ios::binary);

    if (!file)
    {
        cout << "Cannot create output file." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Receiving: " << filename << endl;
    cout << "File size: " << fileSize << " bytes" << endl;

    // Acknowledge file information.
    string ack = "META_ACK";

    sendto(serverSocket, ack.c_str(), (int)ack.size(), 0,
           (sockaddr*)&clientAddr, clientLen);

    unsigned int expectedSeq = 0;
    unsigned long long receivedBytes = 0;

    while (true)
    {
        n = recvfrom(serverSocket, buffer, BUFFER_SIZE, 0,
                     (sockaddr*)&clientAddr, &clientLen);

        if (n <= 0)
            continue;

        string packet(buffer, n);

        // Check for end of file.
        if (packet.rfind("END|", 0) == 0)
        {
            unsigned int totalPackets =
                (unsigned int)stoul(packet.substr(4));

            if (expectedSeq == totalPackets &&
                receivedBytes == fileSize)
            {
                file.close();

                string done = "DONE";

                sendto(serverSocket, done.c_str(),
                       (int)done.size(), 0,
                       (sockaddr*)&clientAddr, clientLen);

                cout << "File received successfully!" << endl;
                cout << "Saved as: " << outputName << endl;
                break;
            }

            // Ask sender to continue from the expected packet.
            string retry = "ACK|" + to_string(expectedSeq);

            sendto(serverSocket, retry.c_str(),
                   (int)retry.size(), 0,
                   (sockaddr*)&clientAddr, clientLen);

            continue;
        }

        // Process data packet.
        if (packet.rfind("DATA|", 0) == 0)
        {
            size_t separator = packet.find('|', 5);

            if (separator == string::npos)
                continue;

            unsigned int seq;

            try
            {
                seq = (unsigned int)stoul(
                    packet.substr(5, separator - 5));
            }
            catch (...)
            {
                continue;
            }

            string data = packet.substr(separator + 1);

            if (seq == expectedSeq &&
                data.size() <= fileSize - receivedBytes)
            {
                file.write(data.data(), data.size());

                if (!file)
                {
                    cout << "File writing failed." << endl;
                    break;
                }

                receivedBytes += data.size();
                expectedSeq++;
            }

            // A duplicate packet is not written again.
            // Its ACK is sent again so the sender can continue.
            if (seq < expectedSeq)
            {
                string response = "ACK|" + to_string(seq);

                sendto(serverSocket, response.c_str(),
                       (int)response.size(), 0,
                       (sockaddr*)&clientAddr, clientLen);
            }
        }
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
