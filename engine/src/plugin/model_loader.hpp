#pragma once

#include <string>

#include "cfdforge/plugin/model.h"

class ModelLoader {
public:
    ModelLoader() = default;
    ~ModelLoader();

    ModelLoader(const ModelLoader&) = delete;
    ModelLoader& operator=(const ModelLoader&) = delete;

    bool Load(const std::string& path, std::string& error);
    const cfdforge_model_v1* Get() const { return model_; }

private:
    void Unload();

    void* handle_ = nullptr;
    const cfdforge_model_v1* model_ = nullptr;
};
