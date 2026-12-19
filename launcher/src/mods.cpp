// See mods.h.

#include "mods.h"

#include "texts.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <iterator>

namespace mods {
namespace {

// A text of the manifest in the launcher's language, or in English, or empty.
std::string translated(const nlohmann::json& manifest, const char* name) {
    const auto found = manifest.find(name);
    if (found == manifest.end() || !found->is_object()) {
        return {};
    }
    for (const char* code : {texts::language_code(), "en"}) {
        const auto text = found->find(code);
        if (text != found->end() && text->is_string()) {
            return text->get<std::string>();
        }
    }
    return {};
}

std::string text_of(const nlohmann::json& manifest, const char* name) {
    const auto found = manifest.find(name);
    return found != manifest.end() && found->is_string() ? found->get<std::string>() : std::string();
}

}  // namespace

std::vector<Mod> load(const std::filesystem::path& folder, const std::vector<std::string>& ids) {
    return load(ids, [&folder](const std::string& id) {
        std::ifstream stream(folder / id / "mod.json", std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
    });
}

std::vector<Mod> load(const std::vector<std::string>& ids,
                      const std::function<std::string(const std::string& id)>& manifest_of) {
    std::vector<Mod> loaded;
    for (const std::string& id : ids) {
        Mod mod;
        mod.id = id;
        mod.name = id;
        const nlohmann::json manifest = nlohmann::json::parse(manifest_of(id), nullptr, /*allow_exceptions=*/false);
        // A mod that the launcher turns on by itself (the cheats, from the options) is not listed.
        if (manifest.is_object() && manifest.value("hidden", false)) {
            continue;
        }
        if (manifest.is_object()) {
            mod.version = text_of(manifest, "version");
            if (const auto authors = manifest.find("authors"); authors != manifest.end() && authors->is_array()) {
                for (const auto& author : *authors) {
                    if (author.is_string()) {
                        mod.authors += (mod.authors.empty() ? "" : ", ") + author.get<std::string>();
                    }
                }
            }
            if (std::string name = translated(manifest, "name"); !name.empty()) {
                mod.name = std::move(name);
            }
            mod.summary = translated(manifest, "summary");
            mod.description = translated(manifest, "description");
            mod.warning = translated(manifest, "warning");
            mod.quality_of_life = text_of(manifest, "category") == "quality_of_life";
            if (const auto settings = manifest.find("settings"); settings != manifest.end() && settings->is_array()) {
                for (const auto& entry : *settings) {
                    const std::string type = entry.is_object() ? entry.value("type", "") : "";
                    if (type != "percent" && type != "switch") {
                        continue;
                    }
                    Setting setting;
                    setting.key = entry.value("key", "");
                    setting.environment = entry.value("environment", "");
                    setting.is_switch = type == "switch";
                    setting.minimum = setting.is_switch ? 0 : entry.value("minimum", 0);
                    setting.maximum = setting.is_switch ? 1 : entry.value("maximum", 100);
                    setting.fallback = entry.value("default", setting.maximum);
                    setting.step = setting.is_switch ? 1 : entry.value("step", 5);
                    setting.label = translated(entry, "label");
                    if (!setting.key.empty() && setting.minimum < setting.maximum) {
                        mod.settings.push_back(std::move(setting));
                    }
                }
            }
        }
        loaded.push_back(std::move(mod));
    }
    std::stable_partition(loaded.begin(), loaded.end(), [](const Mod& mod) { return !mod.quality_of_life; });
    return loaded;
}

}  // namespace mods
