#ifndef AZ1_CONTROLLER_FEATURES_H
#define AZ1_CONTROLLER_FEATURES_H

#include <Arduino.h>
#include <EEPROM.h>

enum PlayMode : uint8_t { PLAY_NORMAL, PLAY_SPLIT, PLAY_LAYER };
enum ScaleMode : uint8_t { SCALE_OFF, SCALE_MAJOR, SCALE_MINOR, SCALE_PENTATONIC };
enum ChordMode : uint8_t { CHORD_OFF, CHORD_MAJOR, CHORD_MINOR, CHORD_SEVENTH };
enum ArpMode : uint8_t { ARP_OFF, ARP_UP, ARP_DOWN, ARP_RANDOM };

enum ControllerAction : uint16_t {
    ACTION_NONE   = 0,
    ACTION_PANIC  = 1 << 0,
    ACTION_PLAY   = 1 << 1,
    ACTION_STOP   = 1 << 2,
    ACTION_RECORD = 1 << 3,
    ACTION_SAVE   = 1 << 4,
    ACTION_EXIT   = 1 << 5
};

struct ControllerSettings {
    uint32_t magic;
    uint8_t version;
    uint8_t playMode;
    uint8_t velocity;
    uint8_t splitNote;
    int8_t octave;
    uint8_t scaleMode;
    uint8_t scaleRoot;
    uint8_t chordMode;
    uint8_t sustainLatch;
    uint8_t arpMode;
    uint8_t arpRateIndex;
    uint8_t arpGate;
    uint8_t autoStart;
    uint8_t joystickDeadzone;
    uint8_t profile;
    uint8_t checksum;
};

struct BranchMenuState {
    uint8_t item;
    bool editing;
};

constexpr uint32_t SETTINGS_MAGIC = 0x415A3146; // "AZ1F"
constexpr uint8_t SETTINGS_VERSION = 1;
constexpr uint8_t PROFILE_COUNT = 4;
constexpr uint8_t BRANCH_ITEM_COUNTS[4] = {6, 5, 7, 6};
constexpr uint16_t ARP_RATES_MS[] = {500, 250, 125, 63};

inline ControllerSettings defaultControllerSettings(uint8_t profile = 0) {
    ControllerSettings value = {};
    value.magic = SETTINGS_MAGIC;
    value.version = SETTINGS_VERSION;
    value.playMode = PLAY_NORMAL;
    value.velocity = 100;
    value.splitNote = 60;
    value.octave = 0;
    value.scaleMode = SCALE_OFF;
    value.scaleRoot = 0;
    value.chordMode = CHORD_OFF;
    value.sustainLatch = 0;
    value.arpMode = ARP_OFF;
    value.arpRateIndex = 1;
    value.arpGate = 70;
    value.autoStart = 0;
    value.joystickDeadzone = 14;
    value.profile = profile % PROFILE_COUNT;
    return value;
}

inline uint8_t settingsChecksum(const ControllerSettings &value) {
    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(&value);
    uint8_t checksum = 0xA5;
    for (size_t i = 0; i < sizeof(ControllerSettings) - 1; ++i) checksum ^= bytes[i];
    return checksum;
}

inline int profileAddress(uint8_t profile) {
    return static_cast<int>(profile % PROFILE_COUNT) * static_cast<int>(sizeof(ControllerSettings));
}

inline bool loadControllerProfile(uint8_t profile, ControllerSettings &value) {
    EEPROM.get(profileAddress(profile), value);
    if (value.magic != SETTINGS_MAGIC || value.version != SETTINGS_VERSION ||
        value.profile != profile || value.checksum != settingsChecksum(value)) {
        value = defaultControllerSettings(profile);
        return false;
    }
    return true;
}

inline void saveControllerProfile(ControllerSettings &value) {
    value.magic = SETTINGS_MAGIC;
    value.version = SETTINGS_VERSION;
    value.profile %= PROFILE_COUNT;
    value.checksum = settingsChecksum(value);
    EEPROM.put(profileAddress(value.profile), value);
}

inline int wrapValue(int value, int minimum, int maximum) {
    if (value > maximum) return minimum;
    if (value < minimum) return maximum;
    return value;
}

inline const char *playModeName(uint8_t value) {
    static const char *names[] = {"NORMAL", "SPLIT", "LAYER"};
    return names[min(value, static_cast<uint8_t>(PLAY_LAYER))];
}

inline const char *scaleModeName(uint8_t value) {
    static const char *names[] = {"OFF", "MAJOR", "MINOR", "PENTA"};
    return names[min(value, static_cast<uint8_t>(SCALE_PENTATONIC))];
}

inline const char *chordModeName(uint8_t value) {
    static const char *names[] = {"OFF", "MAJOR", "MINOR", "7TH"};
    return names[min(value, static_cast<uint8_t>(CHORD_SEVENTH))];
}

inline const char *arpModeName(uint8_t value) {
    static const char *names[] = {"OFF", "UP", "DOWN", "RANDOM"};
    return names[min(value, static_cast<uint8_t>(ARP_RANDOM))];
}

inline const char *noteName(uint8_t note) {
    static const char *names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return names[note % 12];
}

inline const char *branchItemName(uint8_t branch, uint8_t item) {
    static const char *performance[] = {"CUTOFF", "MODE", "OCTAVE", "VELOCITY", "SPLIT", "PANIC"};
    static const char *sound[] = {"RESONANCE", "SCALE", "ROOT", "CHORD", "SUSTAIN"};
    static const char *sequencer[] = {"REVERB", "ARP", "RATE", "GATE", "PLAY", "STOP", "RECORD"};
    static const char *system[] = {"VOLUME", "PROFILE", "AUTO START", "JOY DEAD", "SAVE", "EXIT"};
    if (branch == 0) return performance[min(item, static_cast<uint8_t>(5))];
    if (branch == 1) return sound[min(item, static_cast<uint8_t>(4))];
    if (branch == 2) return sequencer[min(item, static_cast<uint8_t>(6))];
    return system[min(item, static_cast<uint8_t>(5))];
}

inline void branchItemValue(char *buffer, size_t size, uint8_t branch, uint8_t item,
                            const ControllerSettings &settings) {
    if (branch == 0) {
        if (item == 0) snprintf(buffer, size, "RELATIVE");
        else if (item == 1) snprintf(buffer, size, "%s", playModeName(settings.playMode));
        else if (item == 2) snprintf(buffer, size, "%+d", settings.octave);
        else if (item == 3) snprintf(buffer, size, "%u", settings.velocity);
        else if (item == 4) snprintf(buffer, size, "%s%u", noteName(settings.splitNote), settings.splitNote / 12 - 1);
        else snprintf(buffer, size, "PRESS");
    } else if (branch == 1) {
        if (item == 0) snprintf(buffer, size, "RELATIVE");
        else if (item == 1) snprintf(buffer, size, "%s", scaleModeName(settings.scaleMode));
        else if (item == 2) snprintf(buffer, size, "%s", noteName(settings.scaleRoot));
        else if (item == 3) snprintf(buffer, size, "%s", chordModeName(settings.chordMode));
        else snprintf(buffer, size, "%s", settings.sustainLatch ? "ON" : "OFF");
    } else if (branch == 2) {
        if (item == 0) snprintf(buffer, size, "RELATIVE");
        else if (item == 1) snprintf(buffer, size, "%s", arpModeName(settings.arpMode));
        else if (item == 2) snprintf(buffer, size, "%ums", ARP_RATES_MS[settings.arpRateIndex]);
        else if (item == 3) snprintf(buffer, size, "%u%%", settings.arpGate);
        else snprintf(buffer, size, "PRESS");
    } else {
        if (item == 0) snprintf(buffer, size, "RELATIVE");
        else if (item == 1) snprintf(buffer, size, "%u", settings.profile + 1);
        else if (item == 2) snprintf(buffer, size, "%s", settings.autoStart ? "ON" : "OFF");
        else if (item == 3) snprintf(buffer, size, "%u", settings.joystickDeadzone);
        else snprintf(buffer, size, "PRESS");
    }
}

inline void selectBranchItem(BranchMenuState &state, int delta, uint8_t count) {
    if (delta == 0 || count == 0) return;
    state.item = static_cast<uint8_t>(wrapValue(state.item + (delta > 0 ? 1 : -1), 0, count - 1));
}

inline uint16_t activateBranchItem(uint8_t branch, BranchMenuState &state,
                                   ControllerSettings &settings) {
    if (branch == 0 && state.item == 5) return ACTION_PANIC;
    if (branch == 2 && state.item >= 4) {
        if (state.item == 4) return ACTION_PLAY;
        if (state.item == 5) return ACTION_STOP;
        return ACTION_RECORD;
    }
    if (branch == 3 && state.item >= 4) return state.item == 4 ? ACTION_SAVE : ACTION_EXIT;
    if (branch == 1 && state.item == 4) settings.sustainLatch = !settings.sustainLatch;
    else state.editing = !state.editing;
    return ACTION_NONE;
}

inline void adjustBranchItem(uint8_t branch, uint8_t item, int delta, ControllerSettings &settings) {
    const int direction = delta > 0 ? 1 : -1;
    if (branch == 0) {
        if (item == 1) settings.playMode = wrapValue(settings.playMode + direction, PLAY_NORMAL, PLAY_LAYER);
        else if (item == 2) settings.octave = constrain(settings.octave + direction, -4, 4);
        else if (item == 3) settings.velocity = constrain(settings.velocity + direction * (abs(delta) > 2 ? 5 : 1), 1, 127);
        else if (item == 4) settings.splitNote = constrain(settings.splitNote + direction, 24, 96);
    } else if (branch == 1) {
        if (item == 1) settings.scaleMode = wrapValue(settings.scaleMode + direction, SCALE_OFF, SCALE_PENTATONIC);
        else if (item == 2) settings.scaleRoot = wrapValue(settings.scaleRoot + direction, 0, 11);
        else if (item == 3) settings.chordMode = wrapValue(settings.chordMode + direction, CHORD_OFF, CHORD_SEVENTH);
    } else if (branch == 2) {
        if (item == 1) settings.arpMode = wrapValue(settings.arpMode + direction, ARP_OFF, ARP_RANDOM);
        else if (item == 2) settings.arpRateIndex = wrapValue(settings.arpRateIndex + direction, 0, 3);
        else if (item == 3) settings.arpGate = constrain(settings.arpGate + direction * 5, 10, 100);
    } else {
        if (item == 1) settings.profile = wrapValue(settings.profile + direction, 0, PROFILE_COUNT - 1);
        else if (item == 2) settings.autoStart = !settings.autoStart;
        else if (item == 3) settings.joystickDeadzone = constrain(settings.joystickDeadzone + direction, 4, 64);
    }
}

#endif
