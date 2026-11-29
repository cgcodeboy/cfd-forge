#pragma once

#include <string>

#include "cfdforge/plugin/plugin.h"

class PluginLoader {
public:
    PluginLoader() = default;
    ~PluginLoader();

    PluginLoader(const PluginLoader&) = delete;
    PluginLoader& operator=(const PluginLoader&) = delete;

    bool Load(const std::string& path, std::string& error);
    const cfdforge_plugin_v1* Get() const { return plugin_; }

private:
    void Unload();

    void* handle_ = nullptr;
    const cfdforge_plugin_v1* plugin_ = nullptr;
};
