#include "module_manager.h"

#include "log_module.h"
#include "my_module.h"
#include "db_module.h"

// ===================== main =====================
int main() {
    ModuleManager& mgr = ModuleManager::getInstance();

    ADD_MODULE(DbModule);
    //ADD_MODULE(LogModule);
    ADD_MODULE(MyModule);

    SET_INIT_BEFORE_PORT_BIND_PARAMS(DbModule, 23);
    //SET_INIT_AFTER_PORT_BIND_PARAMS(LogModule, 42, "example");
    SET_INIT_AFTER_PORT_BIND_PARAMS(DbModule, "Hello world.");

    // std::cout << "modules:" << mgr.printAllModules() << std::endl;

    if (!mgr.initBeforeServerRun()) {
        std::cout << "InitBeforeServerRun failed." << std::endl;
        return 0;
    }

    // 以下两处调用，实际代码中是通过BigoServer的两个回调函数声明的
    if (!mgr.initBeforePortBind()) {
        std::cout << "initBeforePortBind failed." << std::endl;
        return 0;
    }
    if (!mgr.initAfterPortBind()) {
        std::cout << "initAfterPortBind failed." << std::endl;
        return 0;
    }

    // mgr.printDependencyGraph();

    std::shared_ptr<LogModule> logModule = GET_MODULE(LogModule);
    if (logModule) {
        logModule->log("Hello", 123, 45.67, "world");
    }

    std::shared_ptr<MyModule> module2 = GET_MODULE(MyModule);
    if (module2) module2->foo();

    mgr.shutdownAll();

    return 0;
}
