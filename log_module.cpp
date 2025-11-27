#include "log_module.h"

DEFINE_MODULE_FIELDS(LogModule, 1.0.0)

bool LogModule::initBeforeServerRun() {
    return true;
}

bool LogModule::initBeforePortBind() {
    return true;
}

bool LogModule::initAfterPortBind(int param1, std::string param2) {
    std::cout << "initAfterPortBind " << name() << ", param1:" << param1 << ", param2:" << param2 << std::endl;
    return true;
}

void LogModule::shutdown() {
    std::cout << "shutdown " << name() << std::endl;
}
