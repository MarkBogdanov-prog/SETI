#define WIN32_LEAN_AND_MEAN
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <vector>
#include <conio.h>
#include <process.h>
#include <ctime>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

// Структура для передачи данных
#pragma pack(push, 1)
struct Message {
    int id;
    char text[256];
    time_t timestamp;
};
#pragma pack(pop)

vector<SOCKET> clients;
CRITICAL_SECTION cs;

void SetConsoleEncoding() {
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    system("chcp 1251 > nul");
}

// Поток для обработки клиента
unsigned __stdcall ClientHandler(void* param) {
    SOCKET clientSocket = (SOCKET)param;
    Message msg;

    // Получаем IP клиента
    sockaddr_in addr;
    int addrSize = sizeof(addr);
    getpeername(clientSocket, (sockaddr*)&addr, &addrSize);
    char clientIP[16];
    inet_ntop(AF_INET, &addr.sin_addr, clientIP, 16);

    cout << "[+] Клиент подключился: " << clientIP << endl;

    while (true) {
        // Получаем данные от клиента
        int bytesReceived = recv(clientSocket, (char*)&msg, sizeof(Message), 0);

        if (bytesReceived <= 0) {
            cout << "[-] Клиент отключился: " << clientIP << endl;
            break;
        }

        if (bytesReceived == sizeof(Message)) {
            // Выводим полученное сообщение
            cout << "[ECHO] От " << clientIP << " (ID:" << msg.id
                << "): " << msg.text << endl;

            // Отправляем обратно (эхо)
            send(clientSocket, (char*)&msg, sizeof(Message), 0);

            cout << "[+] Ответ отправлен клиенту " << clientIP << endl;
        }
    }

    // Удаляем клиента из списка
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
    SetConsoleEncoding();

    cout << "===========================================" << endl;
    cout << "     МНОГОПОТОЧНЫЙ ЭХО-СЕРВЕР            " << endl;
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

    cout << "[OK] Сервер запущен!" << endl;
    cout << "[OK] Ожидание подключений..." << endl;
    cout << endl;

    while (true) {
        sockaddr_in clientAddr;
        int clientSize = sizeof(clientAddr);

        SOCKET client = accept(server, (sockaddr*)&clientAddr, &clientSize);

        if (client != INVALID_SOCKET) {
            EnterCriticalSection(&cs);
            clients.push_back(client);
            LeaveCriticalSection(&cs);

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
    for (SOCKET s : clients) {
        closesocket(s);
    }
    clients.clear();
    LeaveCriticalSection(&cs);

    DeleteCriticalSection(&cs);
    closesocket(server);
    WSACleanup();

    cout << "\n[OK] Сервер остановлен" << endl;
    return 0;
}