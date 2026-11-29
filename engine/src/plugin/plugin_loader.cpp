#include "plugin/plugin_loader.hpp"

#include <dlfcn.h>

PluginLoader::~PluginLoader() {
    Unload();
}

bool PluginLoader::Load(const std::string& path, std::string& error) {
    Unload();
    if (path.empty()) {
        error = "plugin path is empty";
        return false;
    }
    handle_ = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (handle_ == nullptr) {
        const char* reason = dlerror();
        error = reason == nullptr ? "dlopen failed" : reason;
        return false;
    }
    auto entry = reinterpret_cast<cfdforge_plugin_entry_fn>(dlsym(handle_, CFDFORGE_PLUGIN_ENTRY_SYMBOL));
    if (entry == nullptr) {
        error = "plugin entry symbol is missing";
        Unload();
        return false;
    }
    plugin_ = entry();
    if (plugin_ == nullptr) {
        error = "plugin entry returned null";
        Unload();
        return false;
    }
    if (plugin_->abi_version != CFDFORGE_PLUGIN_ABI_VERSION) {
        error = "plugin ABI version mismatch";
        Unload();
        return false;
    }
    if (plugin_->id == nullptr || plugin_->name == nullptr) {
        error = "plugin metadata is incomplete";
        Unload();
        return false;
    }
    return true;
}

void PluginLoader::Unload() {
    if (handle_ != nullptr) {
        dlclose(handle_);
        handle_ = nullptr;
    }
    plugin_ = nullptr;
}
