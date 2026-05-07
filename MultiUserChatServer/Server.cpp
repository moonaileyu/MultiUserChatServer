#include <winsock2.h>
#include <iostream>
#include <vector>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int MAX_USERS = 10;
const int BUFFER = 4096;

SOCKET serverSocket;

vector<string> messageLog;
vector<string> users(MAX_USERS);

bool nicknameExists(const string& name)
{
    for (const auto& item : users)
    {
        if (item == name)
        {
            return true;
        }
    }

    return false;
}

int main()
{
    system("title Chat Server");

    WSADATA ws;

    if (WSAStartup(MAKEWORD(2, 2), &ws) != 0)
    {
        cout << "Winsock failed\n";
        return 1;
    }

    serverSocket =
        socket(AF_INET,
            SOCK_STREAM,
            0);

    sockaddr_in serverAddr;

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(7777);

    if (bind(serverSocket,
        (sockaddr*)&serverAddr,
        sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout << "Bind error\n";
        return 2;
    }

    listen(serverSocket, MAX_USERS);

    cout << "Server started\n";

    fd_set socketSet;

    SOCKET clients[MAX_USERS]{};

    while (true)
    {
        FD_ZERO(&socketSet);

        FD_SET(serverSocket, &socketSet);

        for (int i = 0; i < MAX_USERS; i++)
        {
            if (clients[i] != 0)
            {
                FD_SET(clients[i], &socketSet);
            }
        }

        select(0,
            &socketSet,
            NULL,
            NULL,
            NULL);

        sockaddr_in clientAddr;
        int addrSize = sizeof(clientAddr);

        SOCKET newClient;

        if (FD_ISSET(serverSocket, &socketSet))
        {
            newClient =
                accept(serverSocket,
                    (sockaddr*)&clientAddr,
                    &addrSize);

            char nicknameBuffer[BUFFER];

            string nickname;

            while (true)
            {
                char requestName[] =
                    "Enter nickname: ";

                send(newClient,
                    requestName,
                    strlen(requestName),
                    0);

                int nameSize =
                    recv(newClient,
                        nicknameBuffer,
                        BUFFER,
                        0);

                nicknameBuffer[nameSize] = '\0';

                nickname = nicknameBuffer;

                if (nicknameExists(nickname))
                {
                    char error[] =
                        "Nickname already used\n";

                    send(newClient,
                        error,
                        strlen(error),
                        0);
                }
                else
                {
                    break;
                }
            }

            for (int i = 0; i < MAX_USERS; i++)
            {
                if (clients[i] == 0)
                {
                    clients[i] = newClient;
                    users[i] = nickname;
                    break;
                }
            }

            string joinMessage =
                nickname + " joined chat";

            cout << joinMessage << endl;
        }

        for (int i = 0; i < MAX_USERS; i++)
        {
            SOCKET current = clients[i];

            if (FD_ISSET(current, &socketSet))
            {
                char message[BUFFER];

                int size =
                    recv(current,
                        message,
                        BUFFER,
                        0);

                if (size <= 0)
                {
                    closesocket(current);

                    clients[i] = 0;

                    continue;
                }

                message[size] = '\0';

                string text = message;

                if (text == "/exit")
                {
                    string left =
                        users[i] + " disconnected";

                    for (int j = 0; j < MAX_USERS; j++)
                    {
                        if (clients[j] != 0)
                        {
                            send(clients[j],
                                left.c_str(),
                                left.size(),
                                0);
                        }
                    }

                    closesocket(current);

                    clients[i] = 0;
                    users[i] = "";

                    continue;
                }

                if (text == "/online")
                {
                    string online =
                        "Users online:\n";

                    for (const auto& item : users)
                    {
                        if (!item.empty())
                        {
                            online +=
                                "- " + item + "\n";
                        }
                    }

                    send(current,
                        online.c_str(),
                        online.size(),
                        0);

                    continue;
                }

                string finalMessage =
                    "[" + users[i] + "] "
                    + text;

                messageLog.push_back(finalMessage);

                cout << finalMessage << endl;

                for (int j = 0; j < MAX_USERS; j++)
                {
                    if (clients[j] != 0 &&
                        clients[j] != current)
                    {
                        send(clients[j],
                            finalMessage.c_str(),
                            finalMessage.size(),
                            0);
                    }
                }
            }
        }
    }
}