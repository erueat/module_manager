#include "my_module.h"

DEFINE_MODULE_FIELDS(MyModule, 1.3.0)

bool MyModule::initBeforeServerRun() {
    return true;
}
bool MyModule::initBeforePortBind() {
    return true;
}
bool MyModule::initAfterPortBind() {
    std::cout << "initAfterPortBind " << name() << std::endl;
    return true;
}

void MyModule::shutdown() {
    std::cout << "shutdown " << name() << std::endl;
}

void MyModule::foo() {
    std::cout << name() << ".foo" << std::endl;
}
