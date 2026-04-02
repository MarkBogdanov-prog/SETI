#define WIN32_LEAN_AND_MEAN
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <sstream>
#include <fstream>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

// Функция для отправки HTTP запроса
string sendHTTPRequest(const string& server, int port, const string& request) {
    string response;

    // Создание сокета
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        return "Ошибка создания сокета";
    }

    // Получение IP адреса сервера
    hostent* host = gethostbyname(server.c_str());
    if (host == nullptr) {
        closesocket(sock);
        return "Ошибка получения IP адреса";
    }

    // Настройка адреса сервера
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    memcpy(&addr.sin_addr, host->h_addr, host->h_length);

    // Подключение к серверу
    if (connect(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        closesocket(sock);
        return "Ошибка подключения к серверу";
    }

    // Отправка HTTP запроса
    send(sock, request.c_str(), (int)request.length(), 0);

    // Получение ответа
    char buffer[4096];
    int bytesReceived;

    while ((bytesReceived = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytesReceived] = '\0';
        response += buffer;
    }

    closesocket(sock);
    return response;
}

int main() {
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);

    system("cls");
    cout << "===========================================" << endl;
    cout << "         HTTP КЛИЕНТ НА C++               " << endl;
    cout << "===========================================" << endl;
    cout << endl;

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Ошибка WSAStartup" << endl;
        return 1;
    }

    while (true) {
        cout << "Выберите действие:" << endl;
        cout << "1 - Запрос к локальному серверу (localhost:8080)" << endl;
        cout << "2 - Запрос к json.org" << endl;
        cout << "3 - Запрос к library.ru" << endl;
        cout << "4 - Сохранить запрос в файл" << endl;
        cout << "5 - Выход" << endl;
        cout << "> ";

        int choice;
        cin >> choice;
        cin.ignore();

        if (choice == 5) break;

        string server;
        int port = 80;
        string path = "/";
        string request;

        switch (choice) {
        case 1:
            server = "localhost";
            port = 8080;
            break;
        case 2:
            server = "json.org";
            break;
        case 3:
            server = "library.ru";
            break;
        case 4: {
            cout << "Введите сервер (например, example.com): ";
            getline(cin, server);
            cout << "Введите путь (например, /index.html): ";
            getline(cin, path);
            break;
        }
        }

        // Формирование HTTP GET запроса
        request = "GET " + path + " HTTP/1.1\r\n";
        request += "Host: " + server + "\r\n";
        request += "User-Agent: SimpleCPPClient/1.0\r\n";
        request += "Accept: text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8\r\n";
        request += "Accept-Language: ru-RU,ru;q=0.9,en;q=0.8\r\n";
        request += "Connection: close\r\n";
        request += "\r\n";

        cout << "\n--- ОТПРАВЛЯЕМЫЙ ЗАПРОС ---" << endl;
        cout << request << endl;
        cout << "---------------------------" << endl;

        // Сохраняем запрос в файл
        ofstream reqFile("http_request.txt");
        reqFile << request;
        reqFile.close();
        cout << "Запрос сохранен в файл http_request.txt" << endl;

        // Отправляем запрос
        cout << "\nОтправка запроса к " << server << ":" << port << "..." << endl;

        string response = sendHTTPRequest(server, port, request);

        cout << "\n--- ПОЛУЧЕННЫЙ ОТВЕТ (первые 500 символов) ---" << endl;
        cout << response.substr(0, 500) << endl;
        if (response.length() > 500) {
            cout << "... (всего " << response.length() << " байт)" << endl;
        }
        cout << "---------------------------------------------" << endl;

        // Сохраняем ответ в файл
        ofstream respFile("http_response.txt");
        respFile << response;
        respFile.close();
        cout << "Полный ответ сохранен в файл http_response.txt" << endl;

        cout << "\nНажмите Enter для продолжения...";
        cin.get();
        cout << endl;
    }

    WSACleanup();
    return 0;
}