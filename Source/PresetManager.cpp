#include "PresetManager.h"

PresetManager::PresetManager(const juce::String& name)
    : pluginName(name) {
    // Set up preset directory: ~/Library/Application Support/VSTDesigner/Presets/[PluginName]/
    presetDirectory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("VSTDesigner")
        .getChildFile("Presets")
        .getChildFile(pluginName);

    if (!presetDirectory.exists())
        presetDirectory.createDirectory();

    loadPresets();

    // Create built-in presets if none exist
    if (presets.empty()) {
        createBuiltInPresets();
    }
}

void PresetManager::loadPresets() {
    presets.clear();

    // Load all .preset files from directory
    auto presetFiles = presetDirectory.findChildFiles(juce::File::findFiles, false, "*.preset");

    for (const auto& file : presetFiles) {
        auto json = juce::JSON::parse(file);
        if (json.isObject()) {
            presets.push_back(PresetData::fromVar(json));
        }
    }

    // Load favorites list
    loadFavoritesList();

    // Sort by name
    std::sort(presets.begin(), presets.end(), [](const PresetData& a, const PresetData& b) {
        return a.name < b.name;
    });

    if (onPresetsChanged)
        onPresetsChanged();
}

bool PresetManager::savePreset(const juce::String& name, const std::map<juce::String, float>& params) {
    PresetData preset;
    preset.name = name;
    preset.author = "User";
    preset.category = "User";
    preset.timestamp = juce::Time::currentTimeMillis();
    preset.parameterValues = params;

    // Save to file
    juce::File presetFile = presetDirectory.getChildFile(name + ".preset");
    juce::String json = juce::JSON::toString(preset.toVar());

    if (presetFile.replaceWithText(json)) {
        // Add to list
        presets.push_back(preset);

        // Sort by name
        std::sort(presets.begin(), presets.end(), [](const PresetData& a, const PresetData& b) {
            return a.name < b.name;
        });

        // Update current index to point to new preset
        for (size_t i = 0; i < presets.size(); ++i) {
            if (presets[i].name == name) {
                currentPresetIndex = (int)i;
                break;
            }
        }

        if (onPresetsChanged)
            onPresetsChanged();

        return true;
    }

    return false;
}

bool PresetManager::loadPreset(int index) {
    if (index < 0 || index >= (int)presets.size())
        return false;

    currentPresetIndex = index;

    if (onPresetLoaded) {
        onPresetLoaded(presets[index].parameterValues);
    }

    return true;
}

bool PresetManager::deletePreset(int index) {
    if (index < 0 || index >= (int)presets.size())
        return false;

    // Don't delete built-in presets
    if (presets[index].category == "Factory")
        return false;

    // Delete file
    juce::File presetFile = presetDirectory.getChildFile(presets[index].name + ".preset");
    presetFile.deleteFile();

    // Remove from list
    presets.erase(presets.begin() + index);

    // Adjust current index
    if (currentPresetIndex >= (int)presets.size())
        currentPresetIndex = juce::jmax(0, (int)presets.size() - 1);

    if (onPresetsChanged)
        onPresetsChanged();

    return true;
}

void PresetManager::nextPreset() {
    if (presets.empty()) return;

    currentPresetIndex = (currentPresetIndex + 1) % (int)presets.size();
    loadPreset(currentPresetIndex);
}

void PresetManager::previousPreset() {
    if (presets.empty()) return;

    currentPresetIndex--;
    if (currentPresetIndex < 0)
        currentPresetIndex = (int)presets.size() - 1;

    loadPreset(currentPresetIndex);
}

void PresetManager::toggleFavorite(int index) {
    if (index < 0 || index >= (int)presets.size())
        return;

    presets[index].isFavorite = !presets[index].isFavorite;

    // Update the file
    juce::File presetFile = presetDirectory.getChildFile(presets[index].name + ".preset");
    presetFile.replaceWithText(juce::JSON::toString(presets[index].toVar()));

    saveFavoritesList();

    if (onPresetsChanged)
        onPresetsChanged();
}

bool PresetManager::isFavorite(int index) const {
    if (index < 0 || index >= (int)presets.size())
        return false;
    return presets[index].isFavorite;
}

juce::String PresetManager::getCurrentPresetName() const {
    if (currentPresetIndex >= 0 && currentPresetIndex < (int)presets.size())
        return presets[currentPresetIndex].name;
    return "Init";
}

PresetData PresetManager::getPreset(int index) const {
    if (index >= 0 && index < (int)presets.size())
        return presets[index];
    return PresetData();
}

std::vector<PresetData> PresetManager::getFavorites() const {
    std::vector<PresetData> favorites;
    for (const auto& preset : presets) {
        if (preset.isFavorite)
            favorites.push_back(preset);
    }
    return favorites;
}

void PresetManager::createBuiltInPresets() {
    // Init preset - all parameters at default
    PresetData init;
    init.name = "Init";
    init.author = "Factory";
    init.category = "Factory";
    init.timestamp = juce::Time::currentTimeMillis();

    // Clean preset - minimal effect
    PresetData clean;
    clean.name = "Clean";
    clean.author = "Factory";
    clean.category = "Factory";
    clean.timestamp = juce::Time::currentTimeMillis();

    // Warm preset - gentle warmth
    PresetData warm;
    warm.name = "Warm";
    warm.author = "Factory";
    warm.category = "Factory";
    warm.timestamp = juce::Time::currentTimeMillis();

    // Save to disk
    juce::File initFile = presetDirectory.getChildFile("Init.preset");
    initFile.replaceWithText(juce::JSON::toString(init.toVar()));

    juce::File cleanFile = presetDirectory.getChildFile("Clean.preset");
    cleanFile.replaceWithText(juce::JSON::toString(clean.toVar()));

    juce::File warmFile = presetDirectory.getChildFile("Warm.preset");
    warmFile.replaceWithText(juce::JSON::toString(warm.toVar()));

    // Load them
    loadPresets();
}

void PresetManager::saveFavoritesList() {
    juce::File favoritesFile = presetDirectory.getChildFile("favorites.json");

    juce::Array<juce::var> favoriteNames;
    for (const auto& preset : presets) {
        if (preset.isFavorite)
            favoriteNames.add(preset.name);
    }

    juce::DynamicObject::Ptr obj = new juce::DynamicObject();
    obj->setProperty("favorites", favoriteNames);

    favoritesFile.replaceWithText(juce::JSON::toString(juce::var(obj.get())));
}

void PresetManager::loadFavoritesList() {
    juce::File favoritesFile = presetDirectory.getChildFile("favorites.json");

    if (!favoritesFile.existsAsFile())
        return;

    auto json = juce::JSON::parse(favoritesFile);
    if (!json.isObject())
        return;

    auto* obj = json.getDynamicObject();
    if (auto* arr = obj->getProperty("favorites").getArray()) {
        for (const auto& v : *arr) {
            juce::String favName = v.toString();
            for (auto& preset : presets) {
                if (preset.name == favName) {
                    preset.isFavorite = true;
                    break;
                }
            }
        }
    }
}
