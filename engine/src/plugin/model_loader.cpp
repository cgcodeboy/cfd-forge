#include "plugin/model_loader.hpp"

#include <dlfcn.h>

ModelLoader::~ModelLoader() {
    Unload();
}

bool ModelLoader::Load(const std::string& path, std::string& error) {
    Unload();
    if (path.empty()) {
        error = "model path is empty";
        return false;
    }
    handle_ = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (handle_ == nullptr) {
        const char* reason = dlerror();
        error = reason == nullptr ? "dlopen failed" : reason;
        return false;
    }
    auto entry = reinterpret_cast<cfdforge_model_entry_fn>(
        dlsym(handle_, CFDFORGE_MODEL_ENTRY_SYMBOL));
    if (entry == nullptr) {
        error = "model entry symbol is missing";
        Unload();
        return false;
    }
    model_ = entry();
    if (model_ == nullptr) {
        error = "model entry returned null";
        Unload();
        return false;
    }
    if (model_->abi_version != CFDFORGE_MODEL_ABI_VERSION) {
        error = "model ABI version mismatch";
        Unload();
        return false;
    }
    if (model_->id == nullptr || model_->name == nullptr) {
        error = "model metadata is incomplete";
        Unload();
        return false;
    }
    return true;
}

void ModelLoader::Unload() {
    if (handle_ != nullptr) {
        dlclose(handle_);
        handle_ = nullptr;
    }
    model_ = nullptr;
}
