#pragma once

#include "ImageOperation.h"
#include <vector>
#include <functional>
#include <map>
#include <QString>
#include <memory>

// ============================================================================
// OperationRegistry — Plugin-like registration system for image operations
//
// Operations self-register via the REGISTER_OPERATION macro.
// The UI queries the registry to build its toolbar/menu dynamically,
// so adding a new filter = adding one .h/.cpp file + one REGISTER line.
// ============================================================================
class OperationRegistry
{
public:
    using FactoryFunc = std::function<ImageOperationPtr()>;

    static OperationRegistry& instance() {
        static OperationRegistry reg;
        return reg;
    }

    // Register an operation factory by its unique ID
    void registerOperation(const QString& id, FactoryFunc factory) {
        m_factories[id] = factory;
    }

    // Create a new instance of an operation by ID
    ImageOperationPtr create(const QString& id) const {
        auto it = m_factories.find(id);
        if (it != m_factories.end()) {
            return it->second();
        }
        return nullptr;
    }

    // Get all registered operation IDs
    std::vector<QString> registeredIds() const {
        std::vector<QString> ids;
        ids.reserve(m_factories.size());
        for (const auto& pair : m_factories) {
            ids.push_back(pair.first);
        }
        return ids;
    }

    // Get all registered operations grouped by category
    std::map<QString, std::vector<ImageOperationPtr>> operationsByCategory() const {
        std::map<QString, std::vector<ImageOperationPtr>> result;
        for (const auto& pair : m_factories) {
            auto op = pair.second();
            result[op->category()].push_back(op);
        }
        return result;
    }

private:
    OperationRegistry() = default;
    std::map<QString, FactoryFunc> m_factories;
};

// ============================================================================
// Self-registration macro — place in the .cpp file of each operation:
//
//   REGISTER_OPERATION(BlurOperation)
//
// This creates a static initializer that runs before main(), registering
// the operation's factory function with the global registry.
// ============================================================================
#define REGISTER_OPERATION(OpClass) \
    static bool _reg_##OpClass = [] { \
        OperationRegistry::instance().registerOperation( \
            OpClass().id(), \
            []() -> ImageOperationPtr { return std::make_shared<OpClass>(); } \
        ); \
        return true; \
    }();
