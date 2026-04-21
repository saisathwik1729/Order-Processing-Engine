#pragma once
#include <string>
#include <unordered_map>
#include <mutex>
#include <iostream>

class ConfigManager {
private:
    static ConfigManager* instance;
    static std::mutex mtx;

    std::unordered_map<std::string, std::string> settings;

    ConfigManager() {
        settings["currency"]           = "INR";
        settings["max_retries"]        = "3";
        settings["payment_timeout_ms"] = "5000";
        settings["warehouse_city"]     = "Mumbai";
    }

public:
    ConfigManager(const ConfigManager&)            = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;

    // double-checked locking for thread safety
    static ConfigManager* getInstance() {
        if (!instance) {
            std::lock_guard<std::mutex> lock(mtx);
            if (!instance) {
                instance = new ConfigManager();
            }
        }
        return instance;
    }

    std::string get(const std::string& key) const {
        auto it = settings.find(key);
        return (it != settings.end()) ? it->second : "";
    }

    void set(const std::string& key, const std::string& val) {
        std::lock_guard<std::mutex> lock(mtx);
        settings[key] = val;
    }

    void printAll() const {
        std::cout << "\n--- Config ---\n";
        for (auto& [k, v] : settings)
            std::cout << "  " << k << " : " << v << "\n";
    }
};

ConfigManager* ConfigManager::instance = nullptr;
std::mutex     ConfigManager::mtx;
