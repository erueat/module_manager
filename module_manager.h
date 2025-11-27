#pragma once

#include <iostream>
#include <sstream>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <functional>
#include <tuple>
#include <vector>
#include <stdexcept>
#include <typeindex>
#include <typeinfo>

template <std::size_t... I>
struct index_sequence {};

template <std::size_t N, std::size_t... I>
struct make_index_sequence_impl : make_index_sequence_impl<N - 1, N - 1, I...> {};

template <std::size_t... I>
struct make_index_sequence_impl<0, I...> {
    typedef index_sequence<I...> type;
};

template <std::size_t N>
using make_index_sequence = typename make_index_sequence_impl<N>::type;

template <typename F, typename Tuple, std::size_t... I>
inline auto tuple_apply_impl(F&& f, Tuple& t, index_sequence<I...>)
    -> decltype(f(std::get<I>(t)...)) {
    return f(std::get<I>(t)...);
}

template <typename F, typename Tuple>
inline auto tuple_apply(F&& f, Tuple& t) -> decltype(
    tuple_apply_impl(std::forward<F>(f), t, make_index_sequence<std::tuple_size<Tuple>::value>())) {
    return tuple_apply_impl(std::forward<F>(f), t,
                            make_index_sequence<std::tuple_size<Tuple>::value>());
}

// ===================== Module base interfaces =====================
class IModule {
public:
    virtual ~IModule() {}
    virtual bool initBeforeServerRunInternal(void* params) = 0;
    virtual bool initBeforePortBindInternal(void* params) = 0;
    virtual bool initAfterPortBindInternal(void* params)    = 0;
    virtual void shutdown() {}

    virtual std::vector<std::type_index> getDependencies() const {
        return std::vector<std::type_index>();
    }
    virtual const std::string& name() const    = 0;
    virtual const std::string& version() const = 0;
};

template <typename... Args>
struct ParamsPack {
    typedef std::tuple<Args...> Type;
};

template <typename Derived, typename InitBeforeServerRunPack, typename InitBeforePortBindPack, typename InitAfterPortBindPack>
class Module : public IModule {
public:
    typedef typename InitBeforeServerRunPack::Type InitBeforeServerRunParams;
    typedef typename InitBeforePortBindPack::Type InitBeforePortBindParams;
    typedef typename InitAfterPortBindPack::Type InitAfterPortBindParams;
    const std::string& version() const { return Derived::kVersion; }
    const std::string& name() const { return Derived::kName; }

    Module() {
        ((Derived*)this)->registerDependencies();
    }

    // 仿函数包装 initBeforeServerRun
    struct InitBeforeServerRunInvoker {
        Derived* self;
        InitBeforeServerRunInvoker(Derived* s) : self(s) {}
        template <typename... A>
        bool operator()(A&... a) {
            return self->initBeforeServerRun(a...);
        } // 允许空参数
    };

    // 仿函数包装 initBeforePortBind
    struct InitBeforePortBindInvoker {
        Derived* self;
        InitBeforePortBindInvoker(Derived* s) : self(s) {}
        template <typename... A>
        bool operator()(A&... a) {
            return self->initBeforePortBind(a...);
        } // 允许空参数
    };

    // 仿函数包装 init
    struct InitAfterPortBindInvoker {
        Derived* self;
        InitAfterPortBindInvoker(Derived* s) : self(s) {}
        template <typename... A>
        bool operator()(A&... a) {
            return self->initAfterPortBind(a...);
        } // 允许空参数
    };

    bool initBeforeServerRunInternal(void* params) {
        InitBeforeServerRunParams empty; // 当无外部参数时使用默认构造
        InitBeforeServerRunParams& tup = params ? *static_cast<InitBeforeServerRunParams*>(params) : empty;
        InitBeforeServerRunInvoker inv(static_cast<Derived*>(this));
        return tuple_apply(inv, tup);
    }

    bool initBeforePortBindInternal(void* params) {
        InitBeforePortBindParams empty; // 当无外部参数时使用默认构造
        InitBeforePortBindParams& tup = params ? *static_cast<InitBeforePortBindParams*>(params) : empty;
        InitBeforePortBindInvoker inv(static_cast<Derived*>(this));
        return tuple_apply(inv, tup);
    }

    bool initAfterPortBindInternal(void* params) {
        InitAfterPortBindParams empty;
        InitAfterPortBindParams& tup = params ? *static_cast<InitAfterPortBindParams*>(params) : empty;
        InitAfterPortBindInvoker inv(static_cast<Derived*>(this));
        return tuple_apply(inv, tup);
    }

    //virtual void registerDependencies() const {}

    std::vector<std::type_index> getDependencies() const {
        return static_cast<const Derived*>(this)->getDependencies();
    }
};

// ===================== Params holder =====================
template <typename Tuple>
class ParamsHolder {
public:
    Tuple value;
    template <typename... Args>
    explicit ParamsHolder(Args&&... args) : value(std::forward<Args>(args)...) {}
    Tuple& get() { return value; }
};

// ===================== ModuleManager =====================
class ModuleManager {
public:
    static ModuleManager& getInstance() {
        static ModuleManager instance;
        return instance;
    }

    template <typename T>
    std::shared_ptr<T> registerAndCreateModule() {
        static_assert(std::is_base_of<IModule, T>::value, "T must inherit from IModule");
        std::type_index type_id(typeid(T));
        std::unordered_map<std::type_index, std::shared_ptr<IModule> >::iterator it =
            m_modules.find(type_id);
        if (it != m_modules.end()) {
            return std::static_pointer_cast<T>(it->second);
        }
        std::shared_ptr<T> module(new T());
        m_modules[type_id] = module;
        return module;
    }

    template<typename T, typename... Args>
    void setInitBeforeServerRunParams(Args&&... args) {
        typedef typename T::InitBeforeServerRunParams Expected;
        const std::size_t Need = std::tuple_size<Expected>::value;
        static_assert(Need == sizeof...(Args), "InitBeforeServerRun arg count mismatch");
        std::shared_ptr<ParamsHolder<Expected> > holder(
            new ParamsHolder<Expected>(std::forward<Args>(args)...));
        std::type_index type_id(typeid(T));
        m_initBeforeServerRunParams[type_id]  = [holder]() -> void* { return &(holder->get()); };
        m_initBeforeServerRunHolders[type_id] = holder;
    }

    template <typename T, typename... Args>
    void setInitBeforePortBindParams(Args&&... args) {
        typedef typename T::InitBeforePortBindParams Expected;
        const std::size_t Need = std::tuple_size<Expected>::value;
        static_assert(Need == sizeof...(Args), "InitBeforePortBind arg count mismatch");
        std::shared_ptr<ParamsHolder<Expected> > holder(
            new ParamsHolder<Expected>(std::forward<Args>(args)...));
        std::type_index type_id(typeid(T));
        m_initBeforePortBindParams[type_id]  = [holder]() -> void* { return &(holder->get()); };
        m_initBeforePortBindHolders[type_id] = holder;
    }

    template <typename T, typename... Args>
    void setInitAfterPortBindParams(Args&&... args) {
        typedef typename T::InitAfterPortBindParams Expected;
        const std::size_t Need = std::tuple_size<Expected>::value;
        static_assert(Need == sizeof...(Args), "InitAfterPortBind arg count mismatch");
        std::shared_ptr<ParamsHolder<Expected> > holder(
            new ParamsHolder<Expected>(std::forward<Args>(args)...));
        std::type_index type_id(typeid(T));
        m_initAfterPortBindParams[type_id]  = [holder]() -> void* { return &(holder->get()); };
        m_initAfterPortBindHolders[type_id] = holder;
    }

    void collectDependencies() {
        m_dependencies.clear();
        for (std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator it =
                 m_modules.begin();
             it != m_modules.end(); ++it) {
            m_dependencies[it->first] = it->second->getDependencies();
        }
    }

    bool resolveDependencies() {
        collectDependencies();
        m_initOrder.clear();
        std::unordered_set<std::type_index> visited;
        std::unordered_set<std::type_index> visiting;
        for (std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator it =
                 m_modules.begin();
             it != m_modules.end(); ++it) {
            if (visited.find(it->first) == visited.end()) {
                if (!topologicalSort(it->first, visited, visiting)) {
                    std::cerr << "Circular dependency detected!" << std::endl;
                    return false;
                }
            }
        }
        return true;
    }

    bool initBeforeServerRun() {
        if (!resolveDependencies()) {
            std::cerr << "Failed to resolve module dependencies" << std::endl;
            return false;
        }
        std::cout << "Module initialization order: ";
        for (std::size_t i = 0; i < m_initOrder.size(); ++i) {
            std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator it =
                m_modules.find(m_initOrder[i]);
            if (it != m_modules.end()) {
                std::cout << it->second->name() << " ";
            }
        }
        std::cout << std::endl;
        for (std::size_t i = 0; i < m_initOrder.size(); ++i) {
            std::type_index type_id = m_initOrder[i];
            std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator it =
                m_modules.find(type_id);
            if (it != m_modules.end()) {
                void* params = 0;
                std::unordered_map<std::type_index, std::function<void*()> >::const_iterator pit =
                    m_initBeforeServerRunParams.find(type_id);
                if (pit != m_initBeforeServerRunParams.end()) {
                    params = pit->second();
                }
                if (!it->second->initBeforeServerRunInternal(params)) {
                    std::cerr << "InitBeforeServerRun failed for module: " << it->second->name()
                              << std::endl;
                    return false;
                }
            }
        }
        return true;
    }

    bool initBeforePortBind() {
        for (std::size_t i = 0; i < m_initOrder.size(); ++i) {
            std::type_index type_id = m_initOrder[i];
            std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator it =
                m_modules.find(type_id);
            if (it != m_modules.end()) {
                void* params = 0;
                std::unordered_map<std::type_index, std::function<void*()> >::const_iterator pit =
                    m_initBeforePortBindParams.find(type_id);
                if (pit != m_initBeforePortBindParams.end()) {
                    params = pit->second();
                }
                if (!it->second->initBeforePortBindInternal(params)) {
                    std::cerr << "initBeforePortBind failed for module: " << it->second->name() << std::endl;
                    return false;
                }
            }
        }
        return true;
    }

    bool initAfterPortBind() {
        for (std::size_t i = 0; i < m_initOrder.size(); ++i) {
            std::type_index type_id = m_initOrder[i];
            std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator it =
                m_modules.find(type_id);
            if (it != m_modules.end()) {
                void* params = 0;
                std::unordered_map<std::type_index, std::function<void*()> >::const_iterator pit =
                    m_initAfterPortBindParams.find(type_id);
                if (pit != m_initAfterPortBindParams.end()) {
                    params = pit->second();
                }
                if (!it->second->initAfterPortBindInternal(params)) {
                    std::cerr << "initAfterPortBind failed for module: " << it->second->name() << std::endl;
                    return false;
                }
            }
        }
        return true;
    }

    template <typename T>
    std::shared_ptr<T> getModule() {
        std::type_index type_id(typeid(T));
        std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator it =
            m_modules.find(type_id);
        if (it == m_modules.end()) {
            return std::shared_ptr<T>();
        }
        return std::static_pointer_cast<T>(it->second);
    }

    void shutdownAll() {
        for (std::size_t i = m_initOrder.size(); i > 0; --i) {
            std::type_index type_id = m_initOrder[i - 1];
            std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator it =
                m_modules.find(type_id);
            if (it != m_modules.end()) {
                it->second->shutdown();
            }
        }
        m_modules.clear();
        m_initAfterPortBindHolders.clear();
        m_initBeforePortBindHolders.clear();
        m_initBeforeServerRunHolders.clear();
    }

    void printDependencyGraph() const {
        std::cout << "\n=== Module Dependency Graph ===" << std::endl;
        for (std::unordered_map<std::type_index, std::vector<std::type_index> >::const_iterator it =
                 m_dependencies.begin();
             it != m_dependencies.end(); ++it) {
            std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator mit =
                m_modules.find(it->first);
            if (mit != m_modules.end()) {
                std::cout << mit->second->name() << " depends on: ";
                if (it->second.empty()) {
                    std::cout << "(none)";
                } else {
                    for (std::size_t j = 0; j < it->second.size(); ++j) {
                        std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator dit =
                            m_modules.find(it->second[j]);
                        if (dit != m_modules.end()) {
                            std::cout << dit->second->name() << " ";
                        }
                    }
                }
                std::cout << std::endl;
            }
        }
    }

    std::string printAllModules() {
        std::ostringstream oss;
        oss << "[";
        for (std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator it =
                 m_modules.begin();
             it != m_modules.end(); ++it) {
            oss << "{name:" << it->second->name() << ",version:" << it->second->version() << "}";
            std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator nxt = it;
            ++nxt;
            if (nxt != m_modules.end()) {
                oss << ",";
            }
        }
        oss << "]";
        return oss.str();
    }

private:
    ModuleManager() {}
    ~ModuleManager() { shutdownAll(); }

    bool topologicalSort(const std::type_index& type_id,
                         std::unordered_set<std::type_index>& visited,
                         std::unordered_set<std::type_index>& visiting) {
        if (visiting.find(type_id) != visiting.end()) {
            std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator it =
                m_modules.find(type_id);
            if (it != m_modules.end()) {
                std::cerr << "Circular dependency at module: " << it->second->name() << std::endl;
            }
            return false;
        }
        if (visited.find(type_id) != visited.end()) {
            return true;
        }
        visiting.insert(type_id);

        std::unordered_map<std::type_index, std::vector<std::type_index> >::const_iterator depIt =
            m_dependencies.find(type_id);
        if (depIt != m_dependencies.end()) {
            for (std::size_t i = 0; i < depIt->second.size(); ++i) {
                std::type_index dep_type_id = depIt->second[i];
                if (m_modules.find(dep_type_id) == m_modules.end()) {
                    std::unordered_map<std::type_index, std::shared_ptr<IModule> >::const_iterator it =
                        m_modules.find(type_id);
                    std::cerr << "Dependency not found (required by "
                              << (it != m_modules.end() ? it->second->name() : "unknown") << ")"
                              << std::endl;
                    return false;
                }
                if (!topologicalSort(dep_type_id, visited, visiting)) {
                    return false;
                }
            }
        }
        visiting.erase(type_id);
        visited.insert(type_id);
        m_initOrder.push_back(type_id);
        return true;
    }

    std::unordered_map<std::type_index, std::shared_ptr<IModule> > m_modules;
    std::unordered_map<std::type_index, std::vector<std::type_index> > m_dependencies;
    std::vector<std::type_index> m_initOrder;

    std::unordered_map<std::type_index, std::function<void*()> > m_initBeforeServerRunParams;
    std::unordered_map<std::type_index, std::function<void*()> > m_initBeforePortBindParams;
    std::unordered_map<std::type_index, std::function<void*()> > m_initAfterPortBindParams;

    std::unordered_map<std::type_index, std::shared_ptr<void> > m_initBeforeServerRunHolders;
    std::unordered_map<std::type_index, std::shared_ptr<void> > m_initBeforePortBindHolders;
    std::unordered_map<std::type_index, std::shared_ptr<void> > m_initAfterPortBindHolders;
};

// ===================== Helpers & Macros =====================
template <typename... Ts>
static std::vector<std::type_index> depsHelper() {
    std::vector<std::type_index> v;
    int dummy[] = {0, (v.push_back(std::type_index(typeid(Ts))), 0)...};
    (void)dummy;
    return v;
}

template <typename... Ts>
void registerDependenciesHelper() {
    int dummy[] = {0, (ModuleManager::getInstance().registerAndCreateModule<Ts>(), 0)...};
    (void)dummy;
}

#define ADD_MODULE(ModuleClass) ModuleManager::getInstance().registerAndCreateModule<ModuleClass>()
#define GET_MODULE(ModuleClass) ModuleManager::getInstance().getModule<ModuleClass>()
#define SET_INIT_BEFORE_SERVER_RUN_PARAMS(ModuleClass, ...)                                                       \
    ModuleManager::getInstance().setInitBeforeServerRunParams<ModuleClass>(__VA_ARGS__)
#define SET_INIT_BEFORE_PORT_BIND_PARAMS(ModuleClass, ...)                                                       \
    ModuleManager::getInstance().setInitBeforePortBindParams<ModuleClass>(__VA_ARGS__)
#define SET_INIT_AFTER_PORT_BIND_PARAMS(ModuleClass, ...)                                                       \
    ModuleManager::getInstance().setInitAfterPortBindParams<ModuleClass>(__VA_ARGS__)
#define MODULE_DEPENDS(...)                                                                        \
    void registerDependencies() const { registerDependenciesHelper<__VA_ARGS__>(); }      \
    std::vector<std::type_index> getDependencies() const { return depsHelper<__VA_ARGS__>(); }
#define DECLARE_MODULE_FIELDS()                                                                    \
    static const std::string kName;                                                                \
    static const std::string kVersion;
#define DEFINE_MODULE_FIELDS(Class, version)                                                       \
    const std::string Class::kName    = #Class;                                                    \
    const std::string Class::kVersion = #version;
