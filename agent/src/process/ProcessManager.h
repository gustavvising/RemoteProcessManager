#pragma once

#include <vector>
#include <memory>
#include <string>
#include <windows.h>
#include "Process.h"

class ProcessManager {
private:
    std::vector<std::unique_ptr<Process>> processList;

public:
    bool updateProcessList();
    bool killProcessByPid(DWORD pid);
    bool suspendProcess(DWORD pid);
    bool resumeProcess(DWORD pid);
    void printProcessList();
    const std::vector<std::unique_ptr<Process>>& getProcessList() const;

};