#include "../include/secondary.hpp"
#include <unistd.h>
#include <filesystem>
#include <chrono>
#include <thread>
#include <iostream>
#include <atomic>
#include <iomanip>

namespace fs = std::filesystem;

int main() {
    int mode = init();

    if (mode == 0) {
        std::string deviceLabel = getDeviceLabel();

        int device_fd = findDevice(deviceLabel);

        if (device_fd < 0) {
            std::cout << "Device not found.\n";
            return -1;
        }

        std::cout << "\nDevice was found and is connected.\n";

        // Device is now found and connected.

        fs::path filePath = askUserPath();

        if (!fs::exists(filePath)) {
            std::cout << "File does not exist.\n";
            return -1;
        }

        std::optional<std::fstream> fileOpt = openFile(filePath.string(), std::ios::in | std::ios::binary);

        if (!fileOpt.has_value()) {
            std::cout << "Failed to open file.\n";
            return -1;
        }

        uint64_t fileSize = getFileSize(filePath.string());

        FileExtension fileExt = fileExtensionFromString(filePath.extension().string());

        sendAll(device_fd, &fileSize, sizeof(fileSize));
        sendAll(device_fd, &fileExt, sizeof(fileExt));

        char buffer[1024];

        size_t sent = 0;

        while (sent < fileSize) {
            int amountRead = readFile(fileOpt.value(), buffer, sizeof(buffer));

            if (amountRead < 0) {
                std::cout << "Error reading file.\n";
                close(device_fd);
                fileOpt.value().close();
                return -1;
            }

            ssize_t nowSent = sendAll(device_fd, buffer, amountRead);

            if (nowSent < 0) {
                std::cout << "Error sending data.\n";
                close(device_fd);
                fileOpt.value().close();
                return -1;
            }

            sent += nowSent;
        }

        fileOpt.value().close();
        close(device_fd);

        std::cout << "File sent successfully.\n";
    } if (mode == 1) {
        std::cout << "\nWhere would you like to save file?\n>> ";
        std::string path = input();

        if (path.empty()) {
            return -1;
        }

        std::string label = askForLabel();

        int sock_fd = adv(label);

        std::cout << "\nConnected! Wait for sender to start...\n";

        if (sock_fd < 0) {
            std::cout << "Failed to connect to sender.\n";
            return -1;
        }

        uint64_t fileSize;
        FileExtension fileExt;

        if (recvAll(sock_fd, &fileSize, sizeof(fileSize)) < 0) {
            std::cout << "Error receiving file size.\n";
            close(sock_fd);
            return -1;
        }

        if (recvAll(sock_fd, &fileExt, sizeof(fileExt)) < 0) {
            std::cout << "Error receiving file extension.\n";
            close(sock_fd);
            return -1;
        }

        std::optional<std::fstream> fileOpt = openFile(path, std::ios::out | std::ios::binary | std::ios::trunc);

        if (!fileOpt.has_value()) {
            std::cout << "Failed to open file for writing.\n";
            close(sock_fd);
            return -1;
        }

        std::atomic<uint64_t> received(0);
        std::atomic<bool> yesno(true);

        std::chrono::steady_clock::time_point elapsed = std::chrono::steady_clock::now();

        std::thread t([&]() {
            while (yesno.load()) {
                clearTerminal();

                float percentage = received / static_cast<float>(fileSize) * 100.0f;
                std::cout << "In Progress... " << std::fixed << std::setprecision(1) << percentage << "% [";

                int progressBarWidth = 15;
                int pos = static_cast<int>(progressBarWidth * (percentage / 100.0f));
                

                for (int i = 0; i < progressBarWidth; ++i) {
                    if (i < pos) {
                        std::cout << "#";
                    } else {
                        std::cout << "-";
                    }
                }
                std::cout << "]\n";

                double elapsedTime = std::chrono::duration<double>(std::chrono::steady_clock::now() - elapsed).count();

                double mbs = received.load() / elapsedTime / 1'000'000;
                
                std::cout << std::fixed << std::setprecision(1) << mbs << " MB/s of transfer speed.\n" << std::flush;

                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        });

        while (received < fileSize) {
            char buffer[1024];
            int toRead = std::min(static_cast<uint64_t>(sizeof(buffer)), fileSize - received);

            int nowReceived = recvAll(sock_fd, buffer, toRead);

            if (nowReceived < 0) {
                std::cout << "Error receiving data.\n";
                close(sock_fd);
                fileOpt.value().close();
                return -1;
            }

            fileOpt.value().write(buffer, nowReceived);
            received.store(received.load() + nowReceived);
        }

        yesno.store(false);

        if (t.joinable()) {
            t.join();
        }

        return 0;
    }
}
