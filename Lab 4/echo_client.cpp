#define WIN32_LEAN_AND_MEAN
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <conio.h>
#include <process.h>
#include <ctime>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

// Структура для передачи данных (та же, что в сервере)
#pragma pack(push, 1)
struct Message {
    int id;
    char text[256];
    time_t timestamp;
};
#pragma pack(pop)

SOCKET clientSocket;
bool connected = true;

void SetConsoleEncoding() {
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    system("chcp 1251 > nul");
}

// Поток для приема сообщений (эхо от сервера)
unsigned __stdcall ReceiveThread(void*) {
    Message msg;

    while (connected) {
        int bytes = recv(clientSocket, (char*)&msg, sizeof(Message), 0);

        if (bytes == sizeof(Message)) {
            cout << "\n[ЭХО] ID:" << msg.id << " Текст: " << msg.text << endl;
            cout << "> ";
        }
        else if (bytes == 0) {
            cout << "\n[!] Соединение потеряно" << endl;
            connected = false;
            break;
        }

        Sleep(50);
    }
    return 0;
}

int main(int argc, char* argv[]) {
    SetConsoleEncoding();

    string serverIP = "127.0.0.1";
    if (argc > 1) {
        serverIP = argv[1];
    }

    system("cls");
    cout << "===========================================" << endl;
    cout << "           ЭХО-КЛИЕНТ                     " << endl;
    cout << "===========================================" << endl;
    cout << " Сервер: " << serverIP << ":8080" << endl;
    cout << "===========================================" << endl;
    cout << " Введите текст - сервер вернет его обратно" << endl;
    cout << " ESC - выход                              " << endl;
    cout << "===========================================" << endl;
    cout << endl;

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "[ERROR] WSAStartup failed" << endl;
        return 1;
    }

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == INVALID_SOCKET) {
        cout << "[ERROR] Socket creation failed" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);

    if (inet_pton(AF_INET, serverIP.c_str(), &addr.sin_addr) <= 0) {
        cout << "[ERROR] Invalid IP address" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "[*] Подключение к серверу..." << endl;

    if (connect(clientSocket, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "[ERROR] Connection failed" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "[OK] Подключено!" << endl;
    cout << endl;

    // Запускаем поток приема
    unsigned threadId;
    HANDLE hThread = (HANDLE)_beginthreadex(NULL, 0, ReceiveThread, NULL, 0, &threadId);

    string input;
    int msgId = 1;

    cout << "> ";

    while (connected) {
        if (_kbhit()) {
            int key = _getch();

            if (key == 13) { // ENTER
                if (!input.empty()) {
                    // Формируем сообщение
                    Message msg;
                    msg.id = msgId++;
                    strcpy_s(msg.text, input.c_str());
                    msg.timestamp = time(0);

                    // Отправляем на сервер
                    send(clientSocket, (char*)&msg, sizeof(Message), 0);

                    cout << "\n[ОТПРАВЛЕНО] ID:" << msg.id << " Текст: " << input << endl;
                    cout << "> ";
                    input = "";
                }
            }
            else if (key == 27) { // ESC
                break;
            }
            else if (key == 8) { // Backspace
                if (!input.empty()) {
                    input.pop_back();
                    cout << "\r> " << input << " \r> " << input;
                }
            }
            else if (key >= 32 && key <= 126) {
                input += (char)key;
                cout << (char)key;
            }
        }

        Sleep(50);
    }

    connected = false;
    closesocket(clientSocket);
    WSACleanup();

    cout << "\n\n[OK] До свидания!" << endl;
    return 0;
}