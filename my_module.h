#pragma once
#include "module_manager.h"
#include "db_module.h"

class DbModule;

class MyModule : public Module<MyModule, ParamsPack<>, ParamsPack<>, ParamsPack<> > {
public:
    MODULE_DEPENDS(DbModule)
    DECLARE_MODULE_FIELDS();

    MyModule() {}
    ~MyModule() {}
    bool initBeforeServerRun();
    bool initBeforePortBind();
    bool initAfterPortBind();
    void shutdown();

    void foo();
};
