#include "PresetManager.h"
#include "PluginProcessor.h"

namespace ceq {

PresetManager::PresetManager(ContourProcessor& p) : proc(p) { refresh(); }

juce::File PresetManager::userRoot() {
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Contour Audio").getChildFile("Contour EQ").getChildFile("Presets");
}

juce::String PresetManager::sanitise(const juce::String& s) {
    return juce::File::createLegalFileName(s.trim()).substring(0, 64);
}

void PresetManager::refresh() {
    list.clear();
    const auto& fac = factoryPresets();
    for (int fi = 0; fi < (int) fac.size(); ++fi) {
        PresetFolder folder;
        folder.name = fac[(size_t) fi].name;
        for (int pi = 0; pi < (int) fac[(size_t) fi].presets.size(); ++pi) {
            PresetEntry e;
            e.folder = folder.name;
            e.name = fac[(size_t) fi].presets[(size_t) pi].name;
            e.factory = true;
            e.folderIndex = fi;
            e.presetIndex = pi;
            folder.items.push_back(e);
        }
        list.push_back(std::move(folder));
    }

    const auto root = userRoot();
    if (!root.isDirectory()) return;

    auto addUserFolder = [this](const juce::File& dir, const juce::String& name) {
        PresetFolder folder;
        folder.name = name;
        folder.user = true;
        folder.dir = dir;
        auto files = dir.findChildFiles(juce::File::findFiles, false, juce::String("*") + kExt);
        std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b) {
            return a.getFileNameWithoutExtension().compareNatural(b.getFileNameWithoutExtension()) < 0;
        });
        for (const auto& f : files) {
            PresetEntry e;
            e.folder = name;
            e.name = f.getFileNameWithoutExtension();
            e.factory = false;
            e.file = f;
            folder.items.push_back(e);
        }
        list.push_back(std::move(folder));
    };

    auto dirs = root.findChildFiles(juce::File::findDirectories, false);
    std::sort(dirs.begin(), dirs.end(), [](const juce::File& a, const juce::File& b) {
        return a.getFileName().compareNatural(b.getFileName()) < 0;
    });
    for (const auto& d : dirs) addUserFolder(d, d.getFileName());
}

std::vector<PresetEntry> PresetManager::flat() const {
    std::vector<PresetEntry> out;
    for (const auto& f : list)
        for (const auto& e : f.items) out.push_back(e);
    return out;
}

bool PresetManager::readFile(const juce::File& f, BandArray& out) {
    auto xml = juce::XmlDocument::parse(f);
    if (xml == nullptr || !xml->hasTagName("ContourPreset")) return false;
    for (int i = 0; i < kNumBands; ++i) {
        out[(size_t) i] = BandSettings{};
        out[(size_t) i].freq = defaultSlotFreq(i);
    }
    for (auto* b : xml->getChildWithTagNameIterator("Band")) {
        const int i = b->getIntAttribute("index", -1);
        if (i < 0 || i >= kNumBands) continue;
        auto& s = out[(size_t) i];
        s.active = b->getBoolAttribute("active", true);
        s.on = b->getBoolAttribute("on", true);
        s.type = juce::jlimit(0, 4, b->getIntAttribute("type", Bell));
        s.freq = (float) juce::jlimit((double) kMinFreq, (double) kMaxFreq, b->getDoubleAttribute("freq", 1000.0));
        s.gain = (float) juce::jlimit(-(double) kMaxGain, (double) kMaxGain, b->getDoubleAttribute("gain", 0.0));
        s.q = (float) juce::jlimit((double) kMinQ, (double) kMaxQ, b->getDoubleAttribute("q", 1.0));
        s.slope = juce::jlimit(0, 3, b->getIntAttribute("slope", 1));
    }
    return true;
}

bool PresetManager::writeFile(const juce::File& f, const juce::String& name) {
    juce::XmlElement xml("ContourPreset");
    xml.setAttribute("name", name);
    xml.setAttribute("version", 1);
    const auto bands = proc.getBandSettings();
    for (int i = 0; i < kNumBands; ++i) {
        const auto& s = bands[(size_t) i];
        if (!s.active) continue;
        auto* b = xml.createNewChildElement("Band");
        b->setAttribute("index", i);
        b->setAttribute("active", s.active);
        b->setAttribute("on", s.on);
        b->setAttribute("type", s.type);
        b->setAttribute("freq", s.freq);
        b->setAttribute("gain", s.gain);
        b->setAttribute("q", s.q);
        b->setAttribute("slope", s.slope);
    }
    f.getParentDirectory().createDirectory();
    return xml.writeTo(f);
}

bool PresetManager::load(const PresetEntry& e) {
    BandArray bands;
    if (e.factory) {
        const auto& fac = factoryPresets();
        if (e.folderIndex < 0 || e.folderIndex >= (int) fac.size()) return false;
        const auto& fol = fac[(size_t) e.folderIndex];
        if (e.presetIndex < 0 || e.presetIndex >= (int) fol.presets.size()) return false;
        bands = fol.presets[(size_t) e.presetIndex].bands;
    } else if (!readFile(e.file, bands)) {
        return false;
    }
    proc.applyBandSettings(bands, true);
    proc.setPresetInfo(e.name, e.folder, e.factory ? juce::String() : e.file.getFullPathName());
    return true;
}

void PresetManager::step(int direction) {
    const auto all = flat();
    if (all.empty()) return;
    int idx = -1;
    for (int i = 0; i < (int) all.size(); ++i)
        if (all[(size_t) i].name == currentName() && all[(size_t) i].folder == currentFolder()) { idx = i; break; }
    const int n = (int) all.size();
    const int next = idx < 0 ? (direction > 0 ? 0 : n - 1) : ((idx + direction) % n + n) % n;
    load(all[(size_t) next]);
}

juce::String PresetManager::currentName() const { return proc.getPresetName(); }
juce::String PresetManager::currentFolder() const { return proc.getPresetFolder(); }

bool PresetManager::currentIsUser() const {
    const auto path = proc.getPresetPath();
    return path.isNotEmpty() && juce::File(path).existsAsFile();
}

bool PresetManager::saveCurrent() {
    if (!currentIsUser()) return false;
    const juce::File f(proc.getPresetPath());
    const bool ok = writeFile(f, currentName());
    proc.setPresetInfo(currentName(), currentFolder(), f.getFullPathName());
    return ok;
}

bool PresetManager::saveAs(const juce::String& folder, const juce::String& name) {
    const auto cleanName = sanitise(name), cleanFolder = sanitise(folder.isEmpty() ? juce::String(kUserFolder) : folder);
    if (cleanName.isEmpty()) return false;
    const auto f = userRoot().getChildFile(cleanFolder).getChildFile(cleanName + kExt);
    if (!writeFile(f, cleanName)) return false;
    proc.setPresetInfo(cleanName, cleanFolder, f.getFullPathName());
    refresh();
    return true;
}

bool PresetManager::createFolder(const juce::String& name) {
    const auto clean = sanitise(name);
    if (clean.isEmpty()) return false;
    const bool ok = userRoot().getChildFile(clean).createDirectory().wasOk();
    refresh();
    return ok;
}

} // namespace ceq
