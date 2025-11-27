#pragma once

#include "module_manager.h"

class LogModule : public Module<LogModule, ParamsPack<>, ParamsPack<>, ParamsPack<int, std::string> > {
public:
    MODULE_DEPENDS()
    LogModule() {}
    ~LogModule() {}

    DECLARE_MODULE_FIELDS();

    bool initBeforeServerRun();
    bool initBeforePortBind();
    bool initAfterPortBind(int param1, std::string param2);
    void shutdown();

    template <typename T>
    void logImpl(T&& arg) {
        std::cout << std::forward<T>(arg) << std::endl;
    }

    template <typename T0, typename ...T>
    void logImpl(T0&& arg0, T&&... args) {
        std::cout << std::forward<T0>(arg0) << ",";
        logImpl(std::forward<T>(args)...);
    }

    template <typename ...T>
    void log(T&&... args) {
        logImpl(std::forward<T>(args)...);
    }
};
