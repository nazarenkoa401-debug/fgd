

#define _CRT_SECURE_NO_WARNINGS

#include <winsock2.h>
#include <windows.h>
#include <iostream>
#include <string>
#include <cstdint>
#include <vector>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

#define PORT 4444
#define BUFFER_SIZE 65536

// ---------- ПРОТОКОЛ (такой же, как у агента) ----------

bool SendPacket(SOCKET sock, const string& data) {
    uint32_t len = htonl((uint32_t)data.size());
    if (send(sock, (char*)&len, 4, 0) <= 0) return false;
    if (send(sock, data.c_str(), data.size(), 0) <= 0) return false;
    return true;
}

string RecvPacket(SOCKET sock) {
    uint32_t len;
    if (recv(sock, (char*)&len, 4, 0) <= 0) return "";
    len = ntohl(len);
    if (len == 0 || len > BUFFER_SIZE) return "";
    vector<char> buf(len + 1);
    int received = 0;
    while (received < (int)len) {
        int r = recv(sock, buf.data() + received, len - received, 0);
        if (r <= 0) return "";
        received += r;
    }
    buf[len] = '\0';
    return string(buf.data(), len);
}

// ---------- ГЛАВНАЯ ФУНКЦИЯ ----------

int main() {
    // Инициализация сокетов
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    cout << "[*] Server started. Listening on port " << PORT << " ...\n";

    // Создаём серверный сокет
    SOCKET server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock == INVALID_SOCKET) {
        cout << "[-] Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    // Привязываем к порту
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_sock, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        cout << "[-] Bind failed.\n";
        closesocket(server_sock);
        WSACleanup();
        return 1;
    }

    // Слушаем порт
    if (listen(server_sock, 1) == SOCKET_ERROR) {
        cout << "[-] Listen failed.\n";
        closesocket(server_sock);
        WSACleanup();
        return 1;
    }

    // Принимаем подключение
    SOCKET client_sock = accept(server_sock, NULL, NULL);
    if (client_sock == INVALID_SOCKET) {
        cout << "[-] Accept failed.\n";
        closesocket(server_sock);
        WSACleanup();
        return 1;
    }

    cout << "[+] Agent connected.\n";

    // Получаем приветствие от агента (он отправляет его сразу после подключения)
    string welcome = RecvPacket(client_sock);
    if (!welcome.empty()) {
        cout << welcome << endl;
    }

    // Основной цикл – отправляем команды, получаем ответы
    while (true) {
        cout << "> ";
        string cmd;
        getline(cin, cmd);
        if (cmd.empty()) continue;

        // Отправляем команду агенту
        SendPacket(client_sock, cmd);

        // Если команда "exit" – разрываем соединение
        if (cmd == "exit") {
            cout << "[!] Disconnecting...\n";
            break;
        }

        // Получаем ответ
        string response = RecvPacket(client_sock);
        if (response.empty()) {
            cout << "[-] Agent disconnected unexpectedly.\n";
            break;
        }
        cout << response << endl;
    }

    // Закрываем сокеты
    closesocket(client_sock);
    closesocket(server_sock);
    WSACleanup();
    return 0;
}
