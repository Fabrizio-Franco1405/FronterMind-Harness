#pragma once

#include <string>
#include <vector>

namespace fm::tui {

struct ModelProfile {
    std::string name;
    std::string type;
    std::string endpoint;
    std::string model_id;
    std::string api_key;
    std::string binary_path;
    std::string launch_args;
};

class ModelStore {
public:
    ModelStore();

    void load();
    void save() const;

    const std::vector<ModelProfile>& models() const { return models_; }
    int activeIndex() const { return active_index_; }
    const ModelProfile* activeModel() const;

    void addModel(ModelProfile profile, bool set_active = true);
    void removeModel(int index);
    void setActiveIndex(int index);

    std::string configFilePath() const { return config_path_; }

private:
    std::string config_path_;
    std::vector<ModelProfile> models_;
    int active_index_ = -1;
};

} // namespace fm::tui
