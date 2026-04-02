#define WIN32_LEAN_AND_MEAN
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <map>
#include <ctime>
#include <conio.h>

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

int main() {
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    srand((unsigned)time(0));

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Ошибка WSAStartup" << endl;
        return 1;
    }

    SOCKET server = socket(AF_INET, SOCK_DGRAM, 0);
    if (server == INVALID_SOCKET) {
        cout << "Ошибка создания сокета" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9090);

    if (bind(server, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Ошибка bind" << endl;
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout << "========================================" << endl;
    cout << "  UDP СЕРВЕР ЗАПУЩЕН НА ПОРТУ 9090    " << endl;
    cout << "========================================" << endl;
    cout << " ESC - выход" << endl;
    cout << "========================================" << endl;
    cout << endl;

    PasswordRequest req;
    PasswordResponse resp;
    sockaddr_in clientAddr;
    int clientSize = sizeof(clientAddr);

    while (true) {
        int bytes = recvfrom(server, (char*)&req, sizeof(PasswordRequest), 0,
            (sockaddr*)&clientAddr, &clientSize);

        if (bytes == sizeof(PasswordRequest)) {
            char clientIP[16];
            inet_ntop(AF_INET, &clientAddr.sin_addr, clientIP, 16);
            int clientPort = ntohs(clientAddr.sin_port);

            cout << "[" << clientIP << ":" << clientPort << "] ";
            cout << "Запрос #" << req.request_id << " для " << req.site;
            cout << " (длина:" << req.length << ", цифры:" << req.digits;
            cout << ", символы:" << req.symbols << ")" << endl;

            string password = generatePassword(req.length, req.digits, req.symbols);

            resp.request_id = req.request_id;
            strcpy_s(resp.site, req.site);
            strcpy_s(resp.password, password.c_str());
            resp.timestamp = time(0);

            sendto(server, (char*)&resp, sizeof(PasswordResponse), 0,
                (sockaddr*)&clientAddr, clientSize);

            cout << "  -> Отправлен пароль: " << password << endl;
        }

        if (_kbhit() && _getch() == 27) {
            break;
        }

        Sleep(50);
    }

    closesocket(server);
    WSACleanup();

    cout << "\nСервер остановлен" << endl;
    return 0;
}