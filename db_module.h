#pragma once

#include "module_manager.h"
#include "log_module.h"

class LogModule;

class DbModule : public Module<DbModule, ParamsPack<>, ParamsPack<int>, ParamsPack<std::string> > {
public:
    MODULE_DEPENDS(LogModule)
    DbModule() {}
    ~DbModule() {}
    DECLARE_MODULE_FIELDS();

    bool initBeforeServerRun();
    bool initBeforePortBind(int param1);
    bool initAfterPortBind(std::string param1);
    void shutdown();
};
