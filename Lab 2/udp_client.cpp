#define WIN32_LEAN_AND_MEAN
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <conio.h>
#include <sstream>
#include <ctime>
#include <thread>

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

SOCKET clientSocket;
bool running = true;

void receiveThread() {
    char buffer[1024];
    PasswordResponse resp;
    sockaddr_in fromAddr;
    int fromSize = sizeof(fromAddr);

    while (running) {
        int bytes = recvfrom(clientSocket, (char*)&resp, sizeof(PasswordResponse), 0,
            (sockaddr*)&fromAddr, &fromSize);
        if (bytes == sizeof(PasswordResponse)) {
            cout << "\n[ПАРОЛЬ] Запрос " << resp.request_id << ", ";
            cout << resp.site << ": " << resp.password << endl;
            cout << "> ";
        }
        Sleep(50);
    }
}

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);

    string serverIP = "127.0.0.1";
    if (argc > 1) {
        serverIP = argv[1];
    }

    system("cls");
    cout << "========================================" << endl;
    cout << "        UDP КЛИЕНТ                      " << endl;
    cout << "========================================" << endl;
    cout << " Сервер: " << serverIP << ":" << 9090 << endl;
    cout << "========================================" << endl;
    cout << " Формат: сайт,длина,цифры,символы      " << endl;
    cout << " Пример: google,12,1,1                  " << endl;
    cout << "========================================" << endl;
    cout << " ENTER - отправить                      " << endl;
    cout << " ESC - выход                            " << endl;
    cout << "========================================" << endl;
    cout << endl;

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Ошибка WSAStartup" << endl;
        return 1;
    }

    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (clientSocket == INVALID_SOCKET) {
        cout << "Ошибка создания сокета" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(9090);

    if (inet_pton(AF_INET, serverIP.c_str(), &serverAddr.sin_addr) <= 0) {
        cout << "Неверный IP адрес" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Устанавливаем таймаут на прием
    int timeout = 1000; // 1 секунда
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

    thread receiver(receiveThread);

    string input;
    int request_id = 1;

    cout << "> ";

    while (true) {
        if (_kbhit()) {
            int key = _getch();

            if (key == 13) { // ENTER
                if (!input.empty()) {
                    stringstream ss(input);
                    string site;
                    int length = 8, digits = 1, symbols = 1;

                    getline(ss, site, ',');
                    string temp;
                    if (getline(ss, temp, ',')) length = atoi(temp.c_str());
                    if (getline(ss, temp, ',')) digits = atoi(temp.c_str());
                    if (getline(ss, temp, ',')) symbols = atoi(temp.c_str());

                    PasswordRequest req;
                    req.request_id = request_id++;
                    strcpy_s(req.site, site.c_str());
                    req.length = length;
                    req.digits = digits;
                    req.symbols = symbols;
                    req.timestamp = time(0);

                    sendto(clientSocket, (char*)&req, sizeof(PasswordRequest), 0,
                        (sockaddr*)&serverAddr, sizeof(serverAddr));

                    cout << "\n[ОТПРАВЛЕНО] Запрос #" << req.request_id << endl;
                    cout << "> ";
                    input = "";
                }
            }
            else if (key == 27) { // ESC
                break;
            }
            else if (key == 8) { // Backspace
                if (input.length() > 0) {   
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

    running = false;
    receiver.join();
    closesocket(clientSocket);
    WSACleanup();

    cout << "\n\nДо свидания!" << endl;
    return 0;
}