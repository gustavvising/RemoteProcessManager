#include <cstdlib>
#include <iostream>

#include "process/ProcessManager.h"
#include "network/WebSocketClient.h"
#include "utils/StringUtils.h"

int main() {
    try {
        ProcessManager processManager;
        processManager.updateProcessList();

        WebSocketClient client("config.yaml");
        client.connect();
        client.send("test");

        const auto& processList = processManager.getProcessList();

        for (const auto& process : processList) {
            client.send(
                toUtf8(process->getName()) +
                " Pid: " +
                std::to_string(process->getPid()) +
                "\n"
            );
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