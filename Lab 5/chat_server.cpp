#define WIN32_LEAN_AND_MEAN
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <conio.h>
#include <process.h>
#include <ctime>
#include <locale>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

enum PacketType {
    PACKET_LOGIN = 1,
    PACKET_LOGIN_FAIL = 6,
    PACKET_LOGOUT = 2,
    PACKET_PUBLIC = 3,
    PACKET_PRIVATE = 4,
    PACKET_LIST = 5
};

#pragma pack(push, 1)
struct Packet {
    int type;
    char from[32];
    char to[32];
    char message[512];
    time_t timestamp;
};
#pragma pack(pop)

struct ClientInfo {
    SOCKET socket;
    string nickname;
    sockaddr_in addr;
};

vector<ClientInfo> clients;
CRITICAL_SECTION cs;

void SetConsoleEncoding() {
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    system("chcp 1251 > nul");
    setlocale(LC_ALL, "Russian");

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_FONT_INFOEX cfi;
    cfi.cbSize = sizeof(cfi);
    cfi.nFont = 0;
    cfi.dwFontSize.X = 0;
    cfi.dwFontSize.Y = 16;
    cfi.FontFamily = FF_DONTCARE;
    cfi.FontWeight = FW_NORMAL;
    wcscpy_s(cfi.FaceName, L"Consolas");
    SetCurrentConsoleFontEx(hOut, FALSE, &cfi);
}

string convertToUtf8(const string& win1251Str) {
    if (win1251Str.empty()) return "";
    int len = MultiByteToWideChar(1251, 0, win1251Str.c_str(), -1, NULL, 0);
    wchar_t* wstr = new wchar_t[len];
    MultiByteToWideChar(1251, 0, win1251Str.c_str(), -1, wstr, len);

    len = WideCharToMultiByte(CP_UTF8, 0, wstr, -1, NULL, 0, NULL, NULL);
    char* utf8Str = new char[len];
    WideCharToMultiByte(CP_UTF8, 0, wstr, -1, utf8Str, len, NULL, NULL);

    string result(utf8Str);
    delete[] wstr;
    delete[] utf8Str;
    return result;
}

string convertFromUtf8(const string& utf8Str) {
    if (utf8Str.empty()) return "";
    int len = MultiByteToWideChar(CP_UTF8, 0, utf8Str.c_str(), -1, NULL, 0);
    wchar_t* wstr = new wchar_t[len];
    MultiByteToWideChar(CP_UTF8, 0, utf8Str.c_str(), -1, wstr, len);

    len = WideCharToMultiByte(1251, 0, wstr, -1, NULL, 0, NULL, NULL);
    char* win1251Str = new char[len];
    WideCharToMultiByte(1251, 0, wstr, -1, win1251Str, len, NULL, NULL);

    string result(win1251Str);
    delete[] wstr;
    delete[] win1251Str;
    return result;
}

bool isNicknameTaken(const string& nickname) {
    EnterCriticalSection(&cs);
    for (const auto& client : clients) {
        if (client.nickname == nickname) {
            LeaveCriticalSection(&cs);
            return true;
        }
    }
    LeaveCriticalSection(&cs);
    return false;
}

string getClientIP(SOCKET client) {
    sockaddr_in addr;
    int addrSize = sizeof(addr);
    getpeername(client, (sockaddr*)&addr, &addrSize);
    char ip[16];
    inet_ntop(AF_INET, &addr.sin_addr, ip, 16);
    return string(ip);
}

void sendPacket(SOCKET client, const Packet& packet) {
    send(client, (char*)&packet, sizeof(Packet), 0);
}

void broadcast(const Packet& packet, SOCKET exclude = INVALID_SOCKET) {
    EnterCriticalSection(&cs);
    for (const auto& client : clients) {
        if (client.socket != exclude) {
            sendPacket(client.socket, packet);
        }
    }
    LeaveCriticalSection(&cs);
}

void sendPrivate(const string& toNickname, const Packet& packet) {
    EnterCriticalSection(&cs);
    for (const auto& client : clients) {
        if (client.nickname == toNickname) {
            sendPacket(client.socket, packet);
            break;
        }
    }
    LeaveCriticalSection(&cs);
}

void sendUserList() {
    string list = "=== Участники чата MARX ===\n";
    EnterCriticalSection(&cs);
    for (const auto& client : clients) {
        list += "  - " + client.nickname + "\n";
    }
    list += "=============================";
    LeaveCriticalSection(&cs);

    Packet packet;
    packet.type = PACKET_LIST;
    strcpy_s(packet.from, "Marx");
    strcpy_s(packet.to, "");
    string listUtf8 = convertToUtf8(list);
    strcpy_s(packet.message, listUtf8.c_str());
    packet.timestamp = time(0);

    broadcast(packet);
}

unsigned __stdcall ClientHandler(void* param) {
    SOCKET clientSocket = (SOCKET)param;
    Packet packet;
    string nickname;

    string clientIP = getClientIP(clientSocket);
    cout << "[+] Подключение с IP: " << clientIP << endl;

    int bytes = recv(clientSocket, (char*)&packet, sizeof(Packet), 0);
    if (bytes == sizeof(Packet) && packet.type == PACKET_LOGIN) {
        nickname = convertFromUtf8(string(packet.from));

        if (isNicknameTaken(nickname)) {
            cout << "[!] Отказано в подключении: ник '" << nickname << "' уже занят (" << clientIP << ")" << endl;

            Packet failPacket;
            failPacket.type = PACKET_LOGIN_FAIL;
            strcpy_s(failPacket.from, "Marx");
            strcpy_s(failPacket.to, "");
            string msg = "Ник '" + nickname + "' уже используется. Пожалуйста, выберите другой ник.";
            string msgUtf8 = convertToUtf8(msg);
            strcpy_s(failPacket.message, msgUtf8.c_str());
            failPacket.timestamp = time(0);
            sendPacket(clientSocket, failPacket);

            closesocket(clientSocket);
            return 0;
        }

        ClientInfo info;
        info.socket = clientSocket;
        info.nickname = nickname;
        EnterCriticalSection(&cs);
        clients.push_back(info);
        LeaveCriticalSection(&cs);

        cout << "[+] " << nickname << " вошел в чат Marx (" << clientIP << ")" << endl;

        Packet loginPacket;
        loginPacket.type = PACKET_LOGIN;
        strcpy_s(loginPacket.from, "Marx");
        strcpy_s(loginPacket.to, "");
        string msg = "[+] " + nickname + " присоединился к чату Marx";
        string msgUtf8 = convertToUtf8(msg);
        strcpy_s(loginPacket.message, msgUtf8.c_str());
        loginPacket.timestamp = time(0);
        broadcast(loginPacket, clientSocket);

        sendUserList();

        while (true) {
            bytes = recv(clientSocket, (char*)&packet, sizeof(Packet), 0);

            if (bytes <= 0) {
                cout << "[-] " << nickname << " покинул чат Marx (" << clientIP << ")" << endl;
                break;
            }

            if (bytes == sizeof(Packet)) {
                if (packet.type == PACKET_PUBLIC) {
                    string from = convertFromUtf8(string(packet.from));
                    string message = convertFromUtf8(string(packet.message));
                    cout << "[PUB] " << from << ": " << message << endl;

                    Packet publicPacket = packet;
                    publicPacket.timestamp = time(0);
                    broadcast(publicPacket);
                }
                else if (packet.type == PACKET_PRIVATE) {
                    string from = convertFromUtf8(string(packet.from));
                    string to = convertFromUtf8(string(packet.to));
                    string message = convertFromUtf8(string(packet.message));
                    cout << "[PRIV] " << from << " -> " << to << ": " << message << endl;

                    Packet privatePacket = packet;
                    privatePacket.timestamp = time(0);

                    bool receiverExists = false;
                    EnterCriticalSection(&cs);
                    for (const auto& client : clients) {
                        if (client.nickname == to) {
                            receiverExists = true;
                            break;
                        }
                    }
                    LeaveCriticalSection(&cs);

                    if (receiverExists) {
                        sendPrivate(to, privatePacket);

                        Packet confirmPacket = packet;
                        confirmPacket.type = PACKET_PRIVATE;
                        strcpy_s(confirmPacket.from, "Marx");
                        string msg = "[+] Приватное сообщение отправлено пользователю " + to;
                        string msgUtf8 = convertToUtf8(msg);
                        strcpy_s(confirmPacket.message, msgUtf8.c_str());
                        sendPacket(clientSocket, confirmPacket);
                    }
                    else {
                        Packet errorPacket;
                        errorPacket.type = PACKET_PRIVATE;
                        strcpy_s(errorPacket.from, "Marx");
                        string msg = "[!] Пользователь '" + to + "' не найден в чате";
                        string msgUtf8 = convertToUtf8(msg);
                        strcpy_s(errorPacket.message, msgUtf8.c_str());
                        sendPacket(clientSocket, errorPacket);
                    }
                }
                else if (packet.type == PACKET_LIST) {
                    sendUserList();
                }
            }
        }
    }

    EnterCriticalSection(&cs);
    for (auto it = clients.begin(); it != clients.end(); ++it) {
        if (it->socket == clientSocket) {
            nickname = it->nickname;
            clients.erase(it);
            break;
        }
    }
    LeaveCriticalSection(&cs);

    Packet logoutPacket;
    logoutPacket.type = PACKET_LOGOUT;
    strcpy_s(logoutPacket.from, "Marx");
    strcpy_s(logoutPacket.to, "");
    string msg = "[-] " + nickname + " покинул чат Marx";
    string msgUtf8 = convertToUtf8(msg);
    strcpy_s(logoutPacket.message, msgUtf8.c_str());
    logoutPacket.timestamp = time(0);
    broadcast(logoutPacket);

    closesocket(clientSocket);
    return 0;
}

int main() {
    SetConsoleEncoding();

    cout << "===========================================" << endl;
    cout << "           ЧАТ MARX                       " << endl;
    cout << "===========================================" << endl;
    cout << " Сервер слушает порт: 8080                " << endl;
    cout << " ESC - выход                              " << endl;
    cout << "===========================================" << endl;
    cout << endl;

    InitializeCriticalSection(&cs);

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "[ERROR] WSAStartup failed" << endl;
        return 1;
    }

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCKET) {
        cout << "[ERROR] Socket creation failed" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8080);

    if (bind(server, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "[ERROR] Bind failed" << endl;
        closesocket(server);
        WSACleanup();
        return 1;
    }

    if (listen(server, SOMAXCONN) == SOCKET_ERROR) {
        cout << "[ERROR] Listen failed" << endl;
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout << "[OK] Чат MARX запущен!" << endl;
    cout << "[OK] Ожидание участников..." << endl;
    cout << endl;

    while (true) {
        sockaddr_in clientAddr;
        int clientSize = sizeof(clientAddr);

        SOCKET client = accept(server, (sockaddr*)&clientAddr, &clientSize);

        if (client != INVALID_SOCKET) {
            unsigned threadId;
            HANDLE hThread = (HANDLE)_beginthreadex(NULL, 0, ClientHandler, (void*)client, 0, &threadId);
            if (hThread != NULL) {
                CloseHandle(hThread);
            }
        }

        if (_kbhit() && _getch() == 27) {
            break;
        }

        Sleep(50);
    }

    EnterCriticalSection(&cs);
    for (const auto& client : clients) {
        closesocket(client.socket);
    }
    clients.clear();
    LeaveCriticalSection(&cs);

    DeleteCriticalSection(&cs);
    closesocket(server);
    WSACleanup();

    cout << "\n[OK] Чат Marx остановлен" << endl;
    return 0;
}