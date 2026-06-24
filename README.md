# fgd
⚠️ **Это учебный проект.** Он не выполняет вредоносных действий, не скрывает своё окно и не вмешивается в систему.







#define _CRT_SECURE_NO_WARNINGS

#include <winsock2.h>
#include <windows.h>
#include <iostream>
#include <string>
#include <cstdint>
#include <vector>
#include <ctime>

using namespace std;

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "advapi32.lib")

// ---------- НАСТРОЙКИ ----------
#define SERVER_IP "127.0.0.1"   // IP сервера (по умолчанию локальный)
#define SERVER_PORT 4444
#define BUFFER_SIZE 65536

// ---------- ПРОТОКОЛ ----------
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

string GetSysInfo() {
    string res = "=== SYSTEM INFO ===\n";
    char name[256];
    DWORD size = sizeof(name);
    GetComputerNameA(name, &size);
    res += "Computer: " + string(name) + "\n";
    GetUserNameA(name, &size);
    res += "User: " + string(name) + "\n";
    res += "OS: " + string(getenv("OS")) + "\n";
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    res += "Cores: " + to_string(si.dwNumberOfProcessors) + "\n";
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatusEx(&ms);
    res += "RAM: " + to_string(ms.ullTotalPhys / (1024 * 1024)) + " MB\n";
    return res;
}

// Можно добавить другие безопасные команды, например, "ping" или "echo"
string HandleCommand(const string& cmd) {
    if (cmd == "help") {
        return R"(
Available commands:
  help     - show this help
  sysinfo  - get system information
  echo <text> - echo back the text
  exit     - disconnect
)";
    }
    else if (cmd == "sysinfo") {
        return GetSysInfo();
    }
    else if (cmd.rfind("echo ", 0) == 0) {
        return "Echo: " + cmd.substr(5);
    }
    else {
        return "[-] Unknown command. Type 'help'.\n";
    }
}

// ---------- ГЛАВНАЯ ФУНКЦИЯ ----------
int main() {
    // Инициализация сокетов
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    // Показываем окно (не скрываем)
    cout << "[*] Remote System Info Agent started.\n";
    cout << "[*] Connecting to server " << SERVER_IP << ":" << SERVER_PORT << " ...\n";

    SOCKET sock;
    sockaddr_in server;

    while (true) {
        sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock == INVALID_SOCKET) {
            Sleep(5000);
            continue;
        }

        server.sin_family = AF_INET;
        server.sin_port = htons(SERVER_PORT);
        server.sin_addr.s_addr = inet_addr(SERVER_IP);

        if (connect(sock, (sockaddr*)&server, sizeof(server)) == 0) {
            cout << "[+] Connected to server.\n";
            SendPacket(sock, "[+] Agent ready. Type 'help' for commands.\n");

            while (true) {
                string cmd = RecvPacket(sock);
                if (cmd.empty()) break;

                string response = HandleCommand(cmd);
                if (!response.empty()) {
                    SendPacket(sock, response);
                }

                if (cmd == "exit") {
                    SendPacket(sock, "[!] Disconnecting...\n");
                    closesocket(sock);
                    WSACleanup();
                    return 0;
                }
            }
        }

        closesocket(sock);
        Sleep(5000);
    }

    WSACleanup();
    return 0;
} 
