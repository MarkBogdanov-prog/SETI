#define WIN32_LEAN_AND_MEAN
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <vector>
#include <ctime>
#include <conio.h>
#include <process.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

struct PasswordRequest {
    int request_id;
    char site[32];
    int length;
    int digits;
    int symbols;
    time_t timestamp;
};

struct PasswordResponse {
    int request_id;
    char site[32];
    char password[64];
    time_t timestamp;
};

vector<SOCKET> clients;
CRITICAL_SECTION cs;

string generatePassword(int length, int digits, int symbols) {
    string chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    if (digits) chars += "0123456789";
    if (symbols) chars += "!@#$%^&*()_+-=[]{}|;:,.<>?";

    string pass;
    for (int i = 0; i < length; i++) {
        pass += chars[rand() % chars.length()];
    }
    return pass;
}

unsigned __stdcall ClientHandler(void* param) {
    SOCKET clientSocket = (SOCKET)param;
    PasswordRequest req;
    PasswordResponse resp;

    // Получаем IP клиента
    sockaddr_in addr;
    int addrSize = sizeof(addr);
    getpeername(clientSocket, (sockaddr*)&addr, &addrSize);
    char clientIP[16];
    inet_ntop(AF_INET, &addr.sin_addr, clientIP, 16);

    cout << "Новый клиент: " << clientIP << endl;

    while (true) {
        int bytes = recv(clientSocket, (char*)&req, sizeof(PasswordRequest), 0);
        if (bytes <= 0) {
            cout << "Клиент " << clientIP << " отключился" << endl;
            break;
        }

        cout << "Получен запрос от " << clientIP << ": " << req.site
            << " (длина:" << req.length << ", цифры:" << req.digits
            << ", символы:" << req.symbols << ")" << endl;

        string password = generatePassword(req.length, req.digits, req.symbols);

        resp.request_id = req.request_id;
        strcpy_s(resp.site, req.site);
        strcpy_s(resp.password, password.c_str());
        resp.timestamp = time(0);

        send(clientSocket, (char*)&resp, sizeof(PasswordResponse), 0);

        cout << "Отправлен пароль: " << password << endl;

        // Уведомляем других клиентов
        EnterCriticalSection(&cs);
        for (SOCKET client : clients) {
            if (client != clientSocket) {
                string notify = "Клиент " + string(clientIP) + " запросил " + string(req.site);
                send(client, notify.c_str(), (int)notify.length(), 0);
            }
        }
        LeaveCriticalSection(&cs);
    }

    EnterCriticalSection(&cs);
    for (size_t i = 0; i < clients.size(); i++) {
        if (clients[i] == clientSocket) {
            clients.erase(clients.begin() + i);
            break;
        }
    }
    LeaveCriticalSection(&cs);

    closesocket(clientSocket);
    return 0;
}

int main() {
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    srand((unsigned)time(0));

    InitializeCriticalSection(&cs);
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8080);

    bind(server, (sockaddr*)&addr, sizeof(addr));
    listen(server, SOMAXCONN);

    cout << "========================================" << endl;
    cout << "  TCP СЕРВЕР ЗАПУЩЕН НА ПОРТУ 8080    " << endl;
    cout << "========================================" << endl;
    cout << " ESC - выход" << endl;
    cout << "========================================" << endl;
    cout << endl;

    while (true) {
        sockaddr_in clientAddr;
        int clientSize = sizeof(clientAddr);
        SOCKET client = accept(server, (sockaddr*)&clientAddr, &clientSize);

        if (client != INVALID_SOCKET) {
            char clientIP[16];
            inet_ntop(AF_INET, &clientAddr.sin_addr, clientIP, 16);
            cout << "Подключение с IP: " << clientIP << endl;

            EnterCriticalSection(&cs);
            clients.push_back(client);
            LeaveCriticalSection(&cs);

            unsigned threadId;
            _beginthreadex(0, 0, ClientHandler, (void*)client, 0, &threadId);
        }

        if (_kbhit() && _getch() == 27) break;
        Sleep(50);
    }

    for (SOCKET s : clients) closesocket(s);
    closesocket(server);
    WSACleanup();
    DeleteCriticalSection(&cs);

    cout << "\nСервер остановлен" << endl;
    return 0;
}