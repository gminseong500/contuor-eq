#pragma once

#include "Presets.h"
#include <vector>

class ContourProcessor;

namespace ceq {

struct PresetEntry {
    juce::String folder, name;
    bool factory = true;
    int folderIndex = -1, presetIndex = -1; // factory lookup
    juce::File file;                        // user presets
};

struct PresetFolder {
    juce::String name;
    bool user = false;
    juce::File dir;
    std::vector<PresetEntry> items;
};

class PresetManager {
public:
    explicit PresetManager(ContourProcessor& p);

    static juce::File userRoot();
    static constexpr const char* kExt = ".cepreset";
    static constexpr const char* kUserFolder = "User";

    void refresh();
    const std::vector<PresetFolder>& folders() const { return list; }
    std::vector<PresetEntry> flat() const;

    bool load(const PresetEntry& e);
    void step(int direction);

    // Overwrites the current preset if it is a user preset. Returns false when a name is needed.
    bool saveCurrent();
    bool saveAs(const juce::String& folder, const juce::String& name);
    bool createFolder(const juce::String& name);

    juce::String currentName() const;
    juce::String currentFolder() const;
    bool currentIsUser() const;

private:
    ContourProcessor& proc;
    std::vector<PresetFolder> list;

    static juce::String sanitise(const juce::String& s);
    bool writeFile(const juce::File& f, const juce::String& name);
    bool readFile(const juce::File& f, BandArray& out);
};

} // namespace ceq
