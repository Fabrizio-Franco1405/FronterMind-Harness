#include "ModelStore.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

namespace fm::tui {

ModelStore::ModelStore() {
    QString baseDir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (baseDir.isEmpty()) {
        baseDir = QDir::homePath() + QStringLiteral("/.config");
    }
    baseDir += QStringLiteral("/frontermind");
    QDir().mkpath(baseDir);
    config_path_ = (baseDir + QStringLiteral("/models.json")).toStdString();
}

void ModelStore::load() {
    models_.clear();
    active_index_ = -1;

    QFile file(QString::fromStdString(config_path_));
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) return;

    const QJsonObject root = doc.object();
    const QJsonArray arr = root["models"].toArray();
    for (const QJsonValue& val : arr) {
        if (!val.isObject()) continue;
        const QJsonObject obj = val.toObject();
        ModelProfile p;
        p.name        = obj["name"].toString().toStdString();
        p.type        = obj["type"].toString(QStringLiteral("Local")).toStdString();
        p.endpoint    = obj["endpoint"].toString().toStdString();
        p.model_id    = obj["model_id"].toString().toStdString();
        p.api_key     = obj["api_key"].toString().toStdString();
        p.binary_path = obj["binary_path"].toString().toStdString();
        p.launch_args = obj["launch_args"].toString().toStdString();
        if (!p.name.empty() && !p.endpoint.empty()) {
            models_.push_back(std::move(p));
        }
    }

    int idx = root["active_index"].toInt(-1);
    if (idx >= 0 && idx < static_cast<int>(models_.size())) {
        active_index_ = idx;
    } else if (!models_.empty()) {
        active_index_ = 0;
    }
}

void ModelStore::save() const {
    QJsonArray arr;
    for (const auto& p : models_) {
        QJsonObject obj;
        obj["name"]        = QString::fromStdString(p.name);
        obj["type"]        = QString::fromStdString(p.type);
        obj["endpoint"]    = QString::fromStdString(p.endpoint);
        obj["model_id"]    = QString::fromStdString(p.model_id);
        obj["api_key"]     = QString::fromStdString(p.api_key);
        obj["binary_path"] = QString::fromStdString(p.binary_path);
        obj["launch_args"] = QString::fromStdString(p.launch_args);
        arr.append(obj);
    }

    QJsonObject root;
    root["active_index"] = active_index_;
    root["models"] = arr;

    QFile file(QString::fromStdString(config_path_));
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    }
}

const ModelProfile* ModelStore::activeModel() const {
    if (active_index_ >= 0 && active_index_ < static_cast<int>(models_.size())) {
        return &models_[active_index_];
    }
    return nullptr;
}

void ModelStore::addModel(ModelProfile profile, bool set_active) {
    models_.push_back(std::move(profile));
    if (set_active || active_index_ < 0) {
        active_index_ = static_cast<int>(models_.size()) - 1;
    }
    save();
}

void ModelStore::removeModel(int index) {
    if (index < 0 || index >= static_cast<int>(models_.size())) return;
    models_.erase(models_.begin() + index);

    if (models_.empty()) {
        active_index_ = -1;
    } else if (active_index_ >= static_cast<int>(models_.size())) {
        active_index_ = static_cast<int>(models_.size()) - 1;
    }
    save();
}

void ModelStore::setActiveIndex(int index) {
    if (index >= 0 && index < static_cast<int>(models_.size())) {
        active_index_ = index;
        save();
    }
}

} // namespace fm::tui
