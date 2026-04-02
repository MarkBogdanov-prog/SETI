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

SOCKET clientSocket;
bool connected = true;
string myNickname;

void SetConsoleEncoding() {
    // Автоматическая установка кодировки
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    system("chcp 1251 > nul");
    setlocale(LC_ALL, "Russian");

    // Настройка шрифта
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

// Конвертация из Windows-1251 в UTF-8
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

// Конвертация из UTF-8 в Windows-1251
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

string getTimeString(time_t t) {
    struct tm tm;
    localtime_s(&tm, &t);
    char buf[64];
    strftime(buf, sizeof(buf), "%H:%M:%S", &tm);
    return string(buf);
}

unsigned __stdcall ReceiveThread(void*) {
    Packet packet;

    while (connected) {
        int bytes = recv(clientSocket, (char*)&packet, sizeof(Packet), 0);

        if (bytes == sizeof(Packet)) {
            string timeStr = getTimeString(packet.timestamp);
            string message = convertFromUtf8(string(packet.message));
            string from = convertFromUtf8(string(packet.from));

            if (packet.type == PACKET_LOGIN) {
                cout << "\n[СИСТЕМА] " << message << endl;
            }
            else if (packet.type == PACKET_LOGIN_FAIL) {
                cout << "\n[ОШИБКА] " << message << endl;
                connected = false;
                break;
            }
            else if (packet.type == PACKET_LOGOUT) {
                cout << "\n[СИСТЕМА] " << message << endl;
            }
            else if (packet.type == PACKET_PUBLIC) {
                cout << "\n[" << timeStr << "] " << from << ": " << message << endl;
            }
            else if (packet.type == PACKET_PRIVATE) {
                if (string(packet.from) == "Marx") {
                    cout << "\n[СИСТЕМА] " << message << endl;
                }
                else {
                    cout << "\n[ПРИВАТНОЕ][" << timeStr << "] " << from << ": " << message << endl;
                }
            }
            else if (packet.type == PACKET_LIST) {
                cout << "\n" << convertFromUtf8(string(packet.message)) << endl;
            }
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

void showHelp() {
    cout << "\n===========================================" << endl;
    cout << "           ЧАТ MARX - КОМАНДЫ             " << endl;
    cout << "===========================================" << endl;
    cout << "  /help        - показать эту справку" << endl;
    cout << "  /users       - список участников" << endl;
    cout << "  /w ник текст - отправить приватное сообщение" << endl;
    cout << "  /q           - выход" << endl;
    cout << "  просто текст - публичное сообщение" << endl;
    cout << "===========================================" << endl;
}

bool tryLogin(const string& serverIP, const string& nickname) {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "[ERROR] WSAStartup failed" << endl;
        return false;
    }

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == INVALID_SOCKET) {
        cout << "[ERROR] Socket creation failed" << endl;
        WSACleanup();
        return false;
    }

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);

    if (inet_pton(AF_INET, serverIP.c_str(), &addr.sin_addr) <= 0) {
        cout << "[ERROR] Invalid IP address" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return false;
    }

    if (connect(clientSocket, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "[ERROR] Connection failed" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return false;
    }

    Packet loginPacket;
    loginPacket.type = PACKET_LOGIN;
    string nickUtf8 = convertToUtf8(nickname);
    strcpy_s(loginPacket.from, nickUtf8.c_str());
    strcpy_s(loginPacket.to, "");
    strcpy_s(loginPacket.message, "");
    loginPacket.timestamp = time(0);
    send(clientSocket, (char*)&loginPacket, sizeof(Packet), 0);

    struct timeval tv;
    fd_set fds;
    tv.tv_sec = 2;
    tv.tv_usec = 0;
    FD_ZERO(&fds);
    FD_SET(clientSocket, &fds);

    int ret = select(0, &fds, NULL, NULL, &tv);
    if (ret > 0) {
        Packet response;
        int bytes = recv(clientSocket, (char*)&response, sizeof(Packet), 0);
        if (bytes == sizeof(Packet) && response.type == PACKET_LOGIN_FAIL) {
            string errorMsg = convertFromUtf8(string(response.message));
            cout << "\n[ОШИБКА] " << errorMsg << endl;
            closesocket(clientSocket);
            WSACleanup();
            return false;
        }
    }

    return true;
}

int main(int argc, char* argv[]) {
    // Автоматическая установка кодировки (БЕЗ ручного chcp)
    SetConsoleEncoding();

    string serverIP = "127.0.0.1";
    if (argc > 1) {
        serverIP = argv[1];
    }

    system("cls");
    cout << "===========================================" << endl;
    cout << "              ЧАТ MARX                    " << endl;
    cout << "===========================================" << endl;
    cout << " Сервер: " << serverIP << ":8080" << endl;
    cout << "===========================================" << endl;
    cout << endl;

    while (true) {
        cout << "Введите ваш ник: ";
        getline(cin, myNickname);

        if (myNickname.empty()) {
            cout << "[!] Ник не может быть пустым!" << endl;
            continue;
        }

        cout << "[*] Проверка ника..." << endl;

        if (tryLogin(serverIP, myNickname)) {
            break;
        }
        else {
            cout << "[!] Ник '" << myNickname << "' уже занят. Попробуйте другой." << endl;
            cout << endl;
        }
    }

    cout << "[OK] Подключено! Добро пожаловать в чат Marx!" << endl;

    unsigned threadId;
    HANDLE hThread = (HANDLE)_beginthreadex(NULL, 0, ReceiveThread, NULL, 0, &threadId);

    showHelp();
    cout << endl;

    string input;
    cout << "> ";

    while (connected) {
        if (_kbhit()) {
            int key = _getch();

            if (key == 13) {
                if (!input.empty()) {
                    if (input == "/help") {
                        showHelp();
                    }
                    else if (input == "/users") {
                        Packet packet;
                        packet.type = PACKET_LIST;
                        string nickUtf8 = convertToUtf8(myNickname);
                        strcpy_s(packet.from, nickUtf8.c_str());
                        strcpy_s(packet.to, "");
                        strcpy_s(packet.message, "");
                        packet.timestamp = time(0);
                        send(clientSocket, (char*)&packet, sizeof(Packet), 0);
                    }
                    else if (input == "/q") {
                        break;
                    }
                    else if (input.substr(0, 3) == "/w ") {
                        size_t space1 = input.find(' ', 3);
                        if (space1 != string::npos) {
                            string toNick = input.substr(3, space1 - 3);
                            string msg = input.substr(space1 + 1);

                            Packet packet;
                            packet.type = PACKET_PRIVATE;
                            string fromUtf8 = convertToUtf8(myNickname);
                            string toUtf8 = convertToUtf8(toNick);
                            string msgUtf8 = convertToUtf8(msg);
                            strcpy_s(packet.from, fromUtf8.c_str());
                            strcpy_s(packet.to, toUtf8.c_str());
                            strcpy_s(packet.message, msgUtf8.c_str());
                            packet.timestamp = time(0);
                            send(clientSocket, (char*)&packet, sizeof(Packet), 0);
                        }
                        else {
                            cout << "\n[!] Использование: /w ник текст" << endl;
                            cout << "> ";
                        }
                    }
                    else {
                        Packet packet;
                        packet.type = PACKET_PUBLIC;
                        string fromUtf8 = convertToUtf8(myNickname);
                        string msgUtf8 = convertToUtf8(input);
                        strcpy_s(packet.from, fromUtf8.c_str());
                        strcpy_s(packet.to, "");
                        strcpy_s(packet.message, msgUtf8.c_str());
                        packet.timestamp = time(0);
                        send(clientSocket, (char*)&packet, sizeof(Packet), 0);
                    }
                    input = "";
                    cout << "> ";
                }
            }
            else if (key == 27) {
                break;
            }
            else if (key == 8) {
                if (!input.empty()) {
                    input.pop_back();
                    cout << "\r> " << input << " \r> " << input;
                }
            }
            else {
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