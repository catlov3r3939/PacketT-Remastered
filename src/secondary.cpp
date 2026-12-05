#include "secondary.hpp"
#include <cstring>
#include <iostream>
#include <sys/socket.h>
#include <thread>
#include <chrono>
#include <unistd.h>
#include <filesystem>
#include <fstream>
#include <atomic>

namespace fs = std::filesystem;

std::string shortPathintoFull(const std::string& text) {
    if (text != "~" && (text.size() < 2 || text[0] != '~' || text[1] != '/')) {
	    return text;
    }

    const char* homePath = std::getenv("HOME");
    if (homePath == nullptr || *homePath == '\0') {
	    return text;
    }

    if (text == "~") {
	    return fs::path(homePath).string();
    }

    return (fs::path(homePath) / text.substr(2)).string();
}

void print(const std::string& str) {
    printf("%s\n", str.c_str());
}

void clearTerminal() {
    std::cout << "\033[2J\033[H" << std::flush;
}

std::string input() {
    std::string str;
    std::getline(std::cin, str);

    return str;
}

int init() {
    print("Hello! Welcome to PacketT! What would you like to do today?\n");
    print("\n1. Send a file\n2. Receive a file\n3. Exit\n");

    std::string choice = input();

    if (choice.empty() || choice.size() != 1) {
        return -1;
    }

    switch (choice[0]) {
        case '1':
            return 0;
        case '2':
            return 1;
        case '3':
            std::exit(0);
            break;
        default:
            return -1;
    }
}

int broadcast_adv(int sock_fd, const std::string& label) {
    advPacket packet;

    packet.identifier[0] = 0x3;
    packet.identifier[1] = 0x6;
    packet.identifier[2] = 0x9;

    memcpy(packet.label, label.c_str(), (label.size() + 1 < 11) ? label.size() + 1 : 11); // Ensure null-termination and avoid overflow

    sockaddr_in broadcast_addr;
    broadcast_addr.sin_family = AF_INET;
    broadcast_addr.sin_port = htons(3236); // PORT 3236 is the PacketT port
    broadcast_addr.sin_addr.s_addr = htonl(INADDR_BROADCAST); // Make sure you did setsockopt before!

    return sendto(sock_fd, &packet, sizeof(packet), 0,
                  (struct sockaddr*)&broadcast_addr, sizeof(broadcast_addr)) < 0
        ? -1
        : 0;
}

int adv(std::string name) {
    int sock_fd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock_fd < 0) {
        return -1;
    }

    int yes = 1;

    if (setsockopt(sock_fd, SOL_SOCKET, SO_BROADCAST, &yes, sizeof(yes)) < 0) {
        return -1;
    }

    int sock_fdRECV = socket(AF_INET, SOCK_STREAM, 0);

    if (sock_fdRECV < 0) {
        close(sock_fd);
        return -1;
    }

    sockaddr_in recv_addr;
    recv_addr.sin_family = AF_INET;
    recv_addr.sin_port = htons(3236); // PORT 3236 is the PacketT port
    recv_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sock_fdRECV, (struct sockaddr*)&recv_addr, sizeof(recv_addr)) < 0) {
        return -1;
    }

    listen(sock_fdRECV, 1);

    std::atomic<bool> yesno(true);

    std::thread t([&yesno, sock_fd, name]() {
        while (yesno.load()) {
            broadcast_adv(sock_fd, name);
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    });

    int client_fd = accept(sock_fdRECV, nullptr, nullptr);

    yesno.store(false);

    if (t.joinable()) {
        t.join();
    }

    return client_fd;
}

int sendAll(int sock_fd, const void* data, int len) {
    int totalSent = 0;
    const char* dataPtr = static_cast<const char*>(data);

    while (totalSent < len) {
        int bytesSent = send(sock_fd, dataPtr + totalSent, len - totalSent, 0);
        if (bytesSent < 0) {
            return -1;
        }
        totalSent += bytesSent;
    }

    return totalSent;
}

uint64_t recvSize(int sock_fd) {
    uint64_t size;
    int bytesRead = recv(sock_fd, &size, sizeof(size), 0);
    if (bytesRead < 0) {
        return -1;
    }
    return size;
}

int recvAll(int sock_fd, void *data, int len) {
    int totalRecv = 0;
    
    while (totalRecv < len) {
        int bytesRecv = recv(sock_fd, static_cast<char*>(data) + totalRecv, len - totalRecv, 0);
        if (bytesRecv <= 0) {
            return -1; // Error or connection closed
        }
        totalRecv += bytesRecv;
    }

    return totalRecv;
}

int findDevice(const std::string& name) {
    int adv_sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (adv_sock < 0) {
        return -1;
    }

    sockaddr_in recv_addr{};
    recv_addr.sin_family = AF_INET;
    recv_addr.sin_port = htons(3236); // PORT 3236 is the PacketT port
    recv_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(adv_sock, (struct sockaddr*)&recv_addr, sizeof(recv_addr)) < 0) {
        return -1;
    }

    while (true) {
        sockaddr_in sender_addr{};
        socklen_t sender_addr_len = sizeof(sender_addr);
        char buffer[sizeof(advPacket)];

        ssize_t gotten = recvfrom(adv_sock, buffer, sizeof(buffer), 0, (struct sockaddr*)&sender_addr, &sender_addr_len);

        if (gotten < 0 || gotten != sizeof(advPacket)) {
            continue; // Error or not a full packet
        }

        if (std::memcmp(buffer, "\x03\x06\x09", 3) != 0) {
            continue; // Not a valid advPacket
        }

        if (strcmp(buffer + 3, name.c_str()) != 0) {
            continue; // Not the device we're looking for
        }

        close(adv_sock); // Close the UDP socket as we found the device

        int sock_fd = socket(AF_INET, SOCK_STREAM, 0);

        if (sock_fd < 0) {
            return -1;
        }

        sender_addr.sin_port = htons(3236); // PORT 3236 is the PacketT port

        if (connect(sock_fd, (struct sockaddr*)&sender_addr, sizeof(sender_addr)) < 0) {
            close(sock_fd);
            return -1;
        }

        return sock_fd; // Return the connected TCP socket
    }
}

std::optional<std::fstream> openFile(const std::string& path, std::ios_base::openmode flags) {
    if (path.empty())
        return std::nullopt;

    std::string cleanPath = shortPathintoFull(path);

    std::fstream file;
    file.open(cleanPath, flags);

    if (!file.is_open()) {
        return std::nullopt;
    }

    return file;
};

int readFile(std::fstream& file, char* buffer, size_t size) {
    file.read(buffer, size);

    return file.gcount(); // Return the number of bytes actually read
}

int moveReadPointer(std::fstream& file, size_t offset, const std::string& path) {
    if (offset >= fs::file_size(path)) {
        return -1; // Offset is out of bounds
    }

    file.seekg(offset, std::ios::beg);
    if (!file) {
        return -1; // Error seeking
    }
    return 0;
}

uint64_t getFileSize(const std::string& path) {
    if (!fs::exists(shortPathintoFull(path))) {
        return -1; // File does not exist
    }

    return static_cast<uint64_t>(fs::file_size(shortPathintoFull(path)));
}

fs::path askUserPath() {
    std::cout << "Please enter path to file (e.g. /home/user/file.txt)\n>> ";
    std::string pathStr = input();

    return fs::path(pathStr);
}

std::string getDeviceLabel() {
    std::cout << "Please turn in the device label (10 MAX)\n>> ";

    return input();
}

std::string askForLabel() {
    std::cout << "Enter label for this device (10 MAX)\n>> ";

    std::string temp = input();

    if (temp.empty() || temp.size() > 10) {
        std::cout << "Invalid label. Please ensure it is not empty and does not exceed 10 characters.\n";
        return askForLabel(); // Recursively ask again
    }

    return temp;
}



