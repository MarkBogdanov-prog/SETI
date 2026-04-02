#define WIN32_LEAN_AND_MEAN
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <ctime>
#include <conio.h>
#include <vector>
#include <process.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

void SetConsoleEncoding() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    system("chcp 65001 > nul");
}

string getHTTPTime() {
    time_t now = time(0);
    struct tm tm;
    gmtime_s(&tm, &now);
    char buf[128];
    strftime(buf, sizeof(buf), "%a, %d %b %Y %H:%M:%S GMT", &tm);
    return string(buf);
}

string createHTTPResponse(int code, string contentType, string content) {
    stringstream response;

    if (code == 200)
        response << "HTTP/1.1 200 OK\r\n";
    else if (code == 404)
        response << "HTTP/1.1 404 Not Found\r\n";
    else
        response << "HTTP/1.1 500 Internal Server Error\r\n";

    response << "Date: " << getHTTPTime() << "\r\n";
    response << "Server: SimpleCPPServer/1.0\r\n";
    response << "Content-Type: " << contentType << "\r\n";
    response << "Content-Length: " << content.length() << "\r\n";
    response << "Connection: close\r\n";
    response << "\r\n";
    response << content;

    return response.str();
}

string loadFile(const string& filename) {
    ifstream file(filename, ios::binary);
    if (!file.is_open()) return "";
    stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

string getDefaultHTML() {
    return R"(<!DOCTYPE html>
<html>
<head>
    <title>HTTP Server on C++</title>
    <meta charset="UTF-8">
    <style>
        body { font-family: Arial; margin: 40px; background: #f0f0f0; }
        h1 { color: #333; }
        .info { background: white; padding: 20px; border-radius: 5px; box-shadow: 0 2px 5px rgba(0,0,0,0.1); }
        a { color: #0066cc; text-decoration: none; }
        a:hover { text-decoration: underline; }
        .time { color: #666; font-size: 14px; margin-top: 20px; }
    </style>
</head>
<body>
    <div class="info">
        <h1>HTTP Server on C++</h1>
        <p>Server time: <b>)" + getHTTPTime() + R"(</b></p>
        <p>Available pages:</p>
        <ul>
            <li><a href="/">Home</a></li>
            <li><a href="/info">Info</a></li>
            <li><a href="/test">Test</a></li>
        </ul>
        <div class="time">Server time: )" + getHTTPTime() + R"(</div>
    </div>
</body>
</html>
)";
}

string getInfoHTML() {
    return R"(<!DOCTYPE html>
<html>
<head>
    <title>Server Info</title>
    <meta charset="UTF-8">
    <style>
        body { font-family: Arial; margin: 40px; background: #f0f0f0; }
        .info { background: white; padding: 20px; border-radius: 5px; }
    </style>
</head>
<body>
    <div class="info">
        <h1>Server Info</h1>
        <p><b>Type:</b> Simple HTTP Server on C++</p>
        <p><b>Technology:</b> Winsock2, TCP sockets</p>
        <p><b>Supported methods:</b> GET</p>
        <p><b>Port:</b> 8080</p>
        <p><b>Encoding:</b> UTF-8</p>
        <p><a href="/">Back to Home</a></p>
    </div>
</body>
</html>
)";
}

string getTestHTML() {
    return R"(<!DOCTYPE html>
<html>
<head>
    <title>Test Page</title>
    <meta charset="UTF-8">
    <style>
        body { font-family: Arial; margin: 40px; background: #f0f0f0; }
        .info { background: white; padding: 20px; border-radius: 5px; }
        .success { color: green; }
    </style>
</head>
<body>
    <div class="info">
        <h1>Test Page</h1>
        <p class="success">Server is working correctly!</p>
        <p>This page was successfully received from the HTTP server.</p>
        <p><a href="/">Back to Home</a></p>
    </div>
</body>
</html>
)";
}

string handleRequest(const string& request) {
    cout << "\n=== NEW REQUEST ===" << endl;
    cout << request << endl;

    istringstream iss(request);
    string method, path, version;
    iss >> method >> path >> version;

    cout << "Method: " << method << ", Path: " << path << endl;

    if (method != "GET") {
        return createHTTPResponse(405, "text/plain; charset=utf-8", "Method not allowed. Use GET.");
    }

    if (path == "/" || path == "/index.html") {
        return createHTTPResponse(200, "text/html; charset=utf-8", getDefaultHTML());
    }
    else if (path == "/info") {
        return createHTTPResponse(200, "text/html; charset=utf-8", getInfoHTML());
    }
    else if (path == "/test") {
        return createHTTPResponse(200, "text/html; charset=utf-8", getTestHTML());
    }
    else {
        string filename = path.substr(1);
        if (filename.find("..") != string::npos) {
            return createHTTPResponse(403, "text/html; charset=utf-8",
                "<html><body><h1>403 Forbidden</h1></body></html>");
        }

        string content = loadFile(filename);
        if (!content.empty()) {
            string contentType = "text/plain; charset=utf-8";
            if (filename.find(".html") != string::npos)
                contentType = "text/html; charset=utf-8";
            else if (filename.find(".css") != string::npos)
                contentType = "text/css; charset=utf-8";
            else if (filename.find(".js") != string::npos)
                contentType = "application/javascript; charset=utf-8";

            return createHTTPResponse(200, contentType, content);
        }
        else {
            return createHTTPResponse(404, "text/html; charset=utf-8",
                "<html><body><h1>404 Not Found</h1><p>File not found</p></body></html>");
        }
    }
}

unsigned __stdcall ClientHandler(void* param) {
    SOCKET clientSocket = (SOCKET)param;
    char buffer[8192];

    sockaddr_in addr;
    int addrSize = sizeof(addr);
    getpeername(clientSocket, (sockaddr*)&addr, &addrSize);
    char clientIP[16];
    inet_ntop(AF_INET, &addr.sin_addr, clientIP, 16);

    cout << "\n[+] New client: " << clientIP << endl;

    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived > 0) {
        buffer[bytesReceived] = '\0';
        string response = handleRequest(string(buffer));
        send(clientSocket, response.c_str(), (int)response.length(), 0);
        cout << "[+] Response sent to " << clientIP << endl;
    }

    closesocket(clientSocket);
    cout << "[-] Client " << clientIP << " disconnected" << endl;

    return 0;
}

int main() {
    SetConsoleEncoding();

    cout << "===========================================" << endl;
    cout << "      SIMPLE HTTP SERVER ON C++           " << endl;
    cout << "===========================================" << endl;
    cout << " Server listening on port: 8080           " << endl;
    cout << " Open browser: http://localhost:8080      " << endl;
    cout << " ESC - exit                               " << endl;
    cout << "===========================================" << endl;
    cout << endl;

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

    cout << "[OK] Server started successfully!" << endl;
    cout << "[OK] Waiting for connections..." << endl;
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

    cout << "\n[INFO] Shutting down server..." << endl;
    closesocket(server);
    WSACleanup();

    cout << "[OK] Server stopped" << endl;
    return 0;
}