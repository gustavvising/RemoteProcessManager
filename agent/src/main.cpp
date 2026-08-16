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