#include <cstdlib>
#include <iostream>

#include "process/ProcessManager.h"
#include "network/WebSocketClient.h"

int main() {
    try {
        ProcessManager processManager;
        processManager.updateProcessList();

        WebSocketClient client("config.yaml");
        client.connect();
        client.send("test");

        auto processList = processManager.getProcessList();

        auto toUtf8 = [](const std::wstring& w) {
            if (w.empty()) return std::string{};
            int size = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
            std::string s(size, '\0');
            WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), size, nullptr, nullptr);
            return s;
            };

        for (const auto& process : *processList) {
            client.send(toUtf8(process->getName()) + " Pid: " + std::to_string(process->getPid()) + "\n");
        }

        client.run();

        return EXIT_SUCCESS;
    }
    catch (const std::exception& e) {
        std::cerr << "RpmAgent error: "
            << e.what()
            << std::endl;

        return EXIT_FAILURE;
    }
}