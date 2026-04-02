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

SOCKET clientSocket;
bool connected = true;

unsigned __stdcall ReceiveThread(void*) {
    char buffer[1024];
    PasswordResponse resp;

    while (connected) {
        int bytes = recv(clientSocket, (char*)&resp, sizeof(PasswordResponse), 0);
        if (bytes == sizeof(PasswordResponse)) {
            cout << "\n[ПАРОЛЬ] " << resp.site << ": " << resp.password << "\n> ";
        }
        else if (bytes > 0) {
            buffer[bytes] = 0;
            cout << "\n[СЕРВЕР] " << buffer << "\n> ";
        }
        else if (bytes == 0) {
            cout << "\nПотеря связи\n";
            connected = false;
            break;
        }
        Sleep(50);
    }
    return 0;
}

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);

    string serverIP = "127.0.0.1";
    if (argc > 1) serverIP = argv[1];

    cout << "TCP Client\nServer: " << serverIP << "\n\n";

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    inet_pton(AF_INET, serverIP.c_str(), &addr.sin_addr);

    if (connect(clientSocket, (sockaddr*)&addr, sizeof(addr)) == 0) {
        cout << "Connected!\n\n> ";

        unsigned threadId;
        _beginthreadex(0, 0, ReceiveThread, 0, 0, &threadId);

        string input;
        int reqId = 1;

        while (connected) {
            if (_kbhit()) {
                int key = _getch();
                if (key == 13 && !input.empty()) {
                    stringstream ss(input);
                    string site; int len = 8, dig = 1, sym = 1;
                    getline(ss, site, ',');
                    string tmp;
                    if (getline(ss, tmp, ',')) len = atoi(tmp.c_str());
                    if (getline(ss, tmp, ',')) dig = atoi(tmp.c_str());
                    if (getline(ss, tmp, ',')) sym = atoi(tmp.c_str());

                    PasswordRequest req;
                    req.request_id = reqId++;
                    strcpy_s(req.site, site.c_str());
                    req.length = len;
                    req.digits = dig;
                    req.symbols = sym;
                    req.timestamp = time(0);

                    send(clientSocket, (char*)&req, sizeof(PasswordRequest), 0);
                    cout << "\n[ОТПРАВЛЕНО]\n> ";
                    input = "";
                }
                else if (key == 27) {
                    break;
                }
                else if (key == 8 && !input.empty()) {
                    input.pop_back();
                    cout << "\r> " << input << " \r> " << input;
                }
                else if (key >= 32 && key <= 126) {
                    input += (char)key;
                    cout << (char)key;
                }
            }
            Sleep(50);
        }
    }

    closesocket(clientSocket);
    WSACleanup();
    return 0;
}