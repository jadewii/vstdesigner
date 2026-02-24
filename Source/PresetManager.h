#pragma once
#include <JuceHeader.h>

// Single preset data - stores all parameter values
struct PresetData {
    juce::String name;
    juce::String author;
    juce::String category;
    juce::int64 timestamp;
    bool isFavorite = false;

    // Parameter values - map of parameterID -> value
    std::map<juce::String, float> parameterValues;

    juce::var toVar() const {
        juce::DynamicObject::Ptr obj = new juce::DynamicObject();
        obj->setProperty("name", name);
        obj->setProperty("author", author);
        obj->setProperty("category", category);
        obj->setProperty("timestamp", (int)timestamp);
        obj->setProperty("isFavorite", isFavorite);

        juce::DynamicObject::Ptr params = new juce::DynamicObject();
        for (const auto& pair : parameterValues) {
            params->setProperty(pair.first, pair.second);
        }
        obj->setProperty("parameters", juce::var(params.get()));

        return juce::var(obj.get());
    }

    static PresetData fromVar(const juce::var& v) {
        PresetData data;
        if (auto* obj = v.getDynamicObject()) {
            data.name = obj->getProperty("name").toString();
            data.author = obj->getProperty("author").toString();
            data.category = obj->getProperty("category").toString();
            data.timestamp = (juce::int64)obj->getProperty("timestamp");
            data.isFavorite = obj->getProperty("isFavorite");

            if (auto* params = obj->getProperty("parameters").getDynamicObject()) {
                for (const auto& prop : params->getProperties()) {
                    data.parameterValues[prop.name.toString()] = (float)prop.value;
                }
            }
        }
        return data;
    }
};

// Manages presets for a plugin
class PresetManager {
public:
    PresetManager(const juce::String& pluginName);

    // Load all presets from disk
    void loadPresets();

    // Save current state as new preset
    bool savePreset(const juce::String& name, const std::map<juce::String, float>& params);

    // Load preset by index
    bool loadPreset(int index);

    // Delete preset
    bool deletePreset(int index);

    // Navigate presets
    void nextPreset();
    void previousPreset();

    // Favorites
    void toggleFavorite(int index);
    bool isFavorite(int index) const;

    // Getters
    int getCurrentPresetIndex() const { return currentPresetIndex; }
    juce::String getCurrentPresetName() const;
    int getNumPresets() const { return (int)presets.size(); }
    PresetData getPreset(int index) const;
    std::vector<PresetData> getFavorites() const;

    // Callbacks
    std::function<void(const std::map<juce::String, float>&)> onPresetLoaded;
    std::function<void()> onPresetsChanged;

private:
    juce::String pluginName;
    juce::File presetDirectory;
    std::vector<PresetData> presets;
    int currentPresetIndex = 0;

    void createBuiltInPresets();
    void saveFavoritesList();
    void loadFavoritesList();
};
