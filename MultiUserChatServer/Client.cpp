#define WIN32_LEAN_AND_MEAN

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <iostream>
#include <thread>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

const int BUFFER = 4096;

SOCKET clientSocket;

void sendMessages()
{
    while (true)
    {
        char text[BUFFER];

        cin.getline(text, BUFFER);

        send(clientSocket, text, strlen(text), 0);
    }
}

void receiveMessages()
{
    while (true)
    {
        char serverText[BUFFER];

        int size =
            recv(clientSocket,
                serverText,
                BUFFER,
                0);

        if (size <= 0)
        {
            break;
        }

        serverText[size] = '\0';

        cout << serverText << endl;
    }
}

int main()
{
    system("title Chat Client");

    WSADATA ws;

    if (WSAStartup(MAKEWORD(2, 2), &ws) != 0)
    {
        cout << "Winsock error\n";
        return 1;
    }

    addrinfo hints = {};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    addrinfo* info = nullptr;

    getaddrinfo("127.0.0.1",
        "7777",
        &hints,
        &info);

    clientSocket =
        socket(info->ai_family,
            info->ai_socktype,
            info->ai_protocol);

    if (connect(clientSocket,
        info->ai_addr,
        (int)info->ai_addrlen) == SOCKET_ERROR)
    {
        cout << "Connection failed\n";
        return 2;
    }

    thread sender(sendMessages);
    thread receiver(receiveMessages);

    sender.join();
    receiver.join();

    closesocket(clientSocket);

    WSACleanup();

    return 0;
}