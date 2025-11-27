#include "db_module.h"

DEFINE_MODULE_FIELDS(DbModule, 2.1.3)

bool DbModule::initBeforeServerRun() {
    return true;
}

bool DbModule::initBeforePortBind(int param1) {
    std::cout << "initBeforePortBind " << name() << ", param1:" << param1 << std::endl;
    return true;
}

bool DbModule::initAfterPortBind(std::string param1) {
    std::cout << "initAfterPortBind " << name() << ", param1:" << param1 << std::endl;
    return true;
}

void DbModule::shutdown() {
    std::cout << "shutdown " << name() << std::endl;
}
