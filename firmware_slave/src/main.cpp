#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <Encoder.h>
#include <usb_midi.h>  // usbMIDI device from Teensy core
#include <stdint.h>

#include "slave/config.h"
#include "slave/menu_ui.h"

// ============================================================
// 1. CONFIGURATION MATÉRIELLE (CORRIGÉE)
// ============================================================

// --- ENCODEURS ---

// Encodeur 1 (Gauche) - Validé
Encoder enc1(5, 6);   

// Encodeur 2 (L'avant-dernier, celui qui manque)
// On laisse 29, 30 en "supposition". Si ça ne marche pas, ce n'est pas grave pour le menu.
Encoder enc2(29, 30); 

// Encodeur 3 (Tout à droite - LE CHEF DU MENU) - CORRIGÉ
Encoder enc3(31, 32); 

// Encodeur 4 (Le 2ème en partant de la gauche ?) - Validé
Encoder enc4(26, 27); 


// Variables de position pour le Test
long pos1 = -999, pos2 = -999, pos3 = -999, pos4 = -999;

// --- MATRICE ---
constexpr uint8_t ROW_COUNT = 5;
constexpr uint8_t COL_COUNT = 14;
const int rowPins[ROW_COUNT] = {ROW_0, ROW_1, ROW_2, ROW_3, ROW_4};
const int colPins[COL_COUNT] = {COL_0,  COL_1,  COL_2,  COL_3,  COL_4,  COL_5,  COL_6,
                                COL_7,  COL_8,  COL_9,  COL_10, COL_11, COL_12, COL_13};

// Mapping MIDI (Visuel)
const int midiMap[ROW_COUNT][COL_COUNT] = {
    // Row 0 : Contrôles (CC) partiellement mappés
    {DUMMY, DUMMY, DUMMY, LOOP_BUTTON, LOOP_IN_BUTTON, LOOP_OUT_BUTTON, DUMMY, DUMMY, DUMMY, ENCODER_1_BUTTON, ENCODER_2_BUTTON, DUMMY, ENCODER_3_BUTTON, ENCODER_4_BUTTON},
    // Row 1 : Contrôles (CC)
    {DUMMY, DUMMY, DUMMY, CUT_BUTTON, PASTE_BUTTON, SLICE_BUTTON, SAVE_BUTTON, UNDO_BUTTON, DUMMY, DUMMY, DUMMY, DUMMY, DUMMY, DUMMY},
    // Row 2 : Contrôles (CC)
    {DUMMY, DUMMY, DUMMY, CONTROL_BUTTON, RECORD_BUTTON, PLAY_BUTTON, STOP_BUTTON, SETTINGS_BUTTON, TEMPO_BUTTON, MIXER_BUTTON, TRACKS_BUTTON, PLUGINS_BUTTON, MODIFIERS_BUTTON, SEQUENCERS_BUTTON},
    // Row 3 : Notes (instrument)
    {52, 54, 56, 58, 59, 61, 63, 64, 66, 68, 70, 71, 73, 75},
    // Row 4 : Notes (instrument)
    {53, 55, 57, 59, 60, 62, 64, 65, 67, 69, 71, 72, 74, 76},
};
bool prevState[ROW_COUNT][COL_COUNT] = {};
bool rawState[ROW_COUNT][COL_COUNT] = {};
unsigned long rawChangedAt[ROW_COUNT][COL_COUNT] = {};
constexpr unsigned long KEY_DEBOUNCE_MS = 8;
constexpr uint8_t MAX_KEY_VOICES = 8;
struct MidiVoice { uint8_t note; uint8_t channel; };
uint8_t activeNoteCount[16][128] = {};
MidiVoice keyVoices[ROW_COUNT][COL_COUNT][MAX_KEY_VOICES] = {};
uint8_t keyVoiceCount[ROW_COUNT][COL_COUNT] = {};
// Gestion de la touche unique (Row0/Col13) : clic court = entrer, appui long = sortir
constexpr uint8_t KEY_ROW_MENU = 0;
constexpr uint8_t KEY_COL_MENU = 13;
constexpr uint8_t KEY_ROW_CONTROL = 2;
constexpr uint8_t KEY_COL_CONTROL = 3;
bool keyMenuPressed = false;
unsigned long keyMenuPressStart = 0;
int8_t octaveShift = 0;
constexpr int8_t MIN_OCTAVE_SHIFT = -4;
constexpr int8_t MAX_OCTAVE_SHIFT = 4;

ControllerSettings controllerSettings = defaultControllerSettings();
BranchMenuState branchMenus[4] = {{0, true}, {0, true}, {0, true}, {0, true}};
unsigned long encoderButtonPressedAt[4] = {};
bool encoderButtonHeld[4] = {};
uint16_t pendingControllerActions = ACTION_NONE;
constexpr unsigned long ENCODER_LONG_PRESS_MS = 700;
constexpr uint8_t MAX_ARP_VOICES = 56;
struct ArpVoice { bool active; uint8_t row; uint8_t col; MidiVoice voice; };
ArpVoice arpVoices[MAX_ARP_VOICES] = {};
int8_t arpCurrentSlot = -1;
bool arpNoteIsOn = false;
uint8_t arpCursor = 0;
uint8_t previousArpMode = ARP_OFF;
unsigned long arpStepAt = 0;
unsigned long arpGateOffAt = 0;
void clearArpeggiator();
bool dawDisplayDirty = true;
unsigned long lastDawDisplayAt = 0;
constexpr unsigned long DAW_DISPLAY_INTERVAL_MS = 50;

// Helper pour afficher un nom lisible d'un code CC/bouton
const char *buttonName(int code) {
    switch (code) {
        case UNDO_BUTTON: return "UNDO";
        case TEMPO_BUTTON: return "TEMPO";
        case SAVE_BUTTON: return "SAVE";
        case SETTINGS_BUTTON: return "SETTINGS";
        case TRACKS_BUTTON: return "TRACKS";
        case MIXER_BUTTON: return "MIXER";
        case PLUGINS_BUTTON: return "PLUGINS";
        case MODIFIERS_BUTTON: return "MODIFIERS";
        case SEQUENCERS_BUTTON: return "SEQ";
        case LOOP_IN_BUTTON: return "LOOP IN";
        case LOOP_OUT_BUTTON: return "LOOP OUT";
        case LOOP_BUTTON: return "LOOP";
        case CUT_BUTTON: return "CUT";
        case PASTE_BUTTON: return "PASTE";
        case SLICE_BUTTON: return "SLICE";
        case RECORD_BUTTON: return "REC";
        case PLAY_BUTTON: return "PLAY";
        case STOP_BUTTON: return "STOP";
        case CONTROL_BUTTON: return "CTRL";
        case OCTAVE_CHANGE: return "OCT";
        case PLUS_BUTTON: return "+";
        case MINUS_BUTTON: return "-";
        default: {
            // Si ce n'est pas un CC connu, on retourne le nom de note (ex: C#4)
            static char noteBuf[6];
            if (code >= 0 && code <= 127) {
                static const char *names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
                int octave = (code / 12) - 1;
                const char *n = names[code % 12];
                snprintf(noteBuf, sizeof(noteBuf), "%s%d", n, octave);
                return noteBuf;
            }
            return "EMPTY";
        }
    }
}

// --- ECRANS ---
U8G2_SSD1306_128X64_NONAME_F_HW_I2C leftEye(U8G2_R2, U8X8_PIN_NONE);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C rightEye(U8G2_R2, U8X8_PIN_NONE);

// --- DEBUT INTEGRATION TEENSY MAITRE ---
HardwareSerial &masterSerial = Serial1;      // Lien physique vers le Maître
// --- FIN INTEGRATION ---

// --- MIDI OUT (USB + Serial1) ---
constexpr uint8_t MIDI_CH_NOTES = 1;   // Canal pour les notes
// Canal interne reserve au panneau Az-1. Le maitre l'intercepte avant le
// routage vers les moteurs de synthese (le canal 2 appartient au Dexed 2).
constexpr uint8_t MIDI_CH_PANEL = 16;
constexpr uint8_t MIDI_CH_CC    = MIDI_CH_PANEL;
constexpr uint8_t MIDI_CH_ENC   = MIDI_CH_PANEL;

int lastJoy = -1;
int lastMod = -1;
int joystickCenter = 512;
constexpr int JOYSTICK_DEADZONE = 14;
constexpr unsigned long MIDI_HEARTBEAT_INTERVAL_MS = 300;
constexpr unsigned long MIDI_STATE_REFRESH_MS = 1000;
unsigned long lastMidiHeartbeatAt = 0;
unsigned long lastMidiStateRefreshAt = 0;

inline void writeNoteMessage(bool pressed, uint8_t note, uint8_t channel) {
    uint8_t status = (pressed ? 0x90 : 0x80) | (channel - 1);
    masterSerial.write(status); masterSerial.write(note); masterSerial.write(pressed ? controllerSettings.velocity : 0);
    if (pressed) usbMIDI.sendNoteOn(note, controllerSettings.velocity, channel);
    else usbMIDI.sendNoteOff(note, 0, channel);
}

inline void sendNote(bool pressed, uint8_t note, uint8_t channel) {
    channel = constrain(channel, 1, 16);
    if (pressed) {
        if (activeNoteCount[channel - 1][note] < 0xFF) ++activeNoteCount[channel - 1][note];
        uint8_t status = 0x90 | (channel - 1);
        masterSerial.write(status); masterSerial.write(note); masterSerial.write(controllerSettings.velocity);
        usbMIDI.sendNoteOn(note, controllerSettings.velocity, channel);
        return;
    }

    if (activeNoteCount[channel - 1][note] == 0) return;
    --activeNoteCount[channel - 1][note];
    // Deux touches physiques peuvent partager la meme note dans midiMap. La
    // note reste active tant que la derniere de ces touches n'est pas relachee.
    if (activeNoteCount[channel - 1][note] == 0) writeNoteMessage(false, note, channel);
}

inline void sendCC(uint8_t cc, uint8_t val, uint8_t ch) {
    masterSerial.write(0xB0 | (ch - 1)); masterSerial.write(cc); masterSerial.write(val);
    usbMIDI.sendControlChange(cc, val, ch);
}

inline void sendCCRelative(uint8_t cc, int delta, uint8_t ch) {
    if (delta == 0) return;
    const uint8_t magnitude = static_cast<uint8_t>(min(labs(delta), 63L));
    const uint8_t val = delta > 0 ? magnitude : static_cast<uint8_t>(0x40 | magnitude);
    sendCC(cc, val, ch);
}

inline void sendPitchBend(uint16_t bend, uint8_t ch) {
    masterSerial.write(0xE0 | (ch - 1));
    masterSerial.write(bend & 0x7F);
    masterSerial.write((bend >> 7) & 0x7F);
    usbMIDI.sendPitchBend(bend - 8192, ch);
}

void allNotesOff() {
    clearArpeggiator();
    for (uint8_t channel = 1; channel <= 16; ++channel) {
        for (uint8_t note = 0; note < 128; ++note) {
            if (activeNoteCount[channel - 1][note] > 0) writeNoteMessage(false, note, channel);
            activeNoteCount[channel - 1][note] = 0;
        }
    }
    for (uint8_t row = 0; row < ROW_COUNT; ++row) {
        for (uint8_t col = 0; col < COL_COUNT; ++col) keyVoiceCount[row][col] = 0;
    }
    sendCC(123, 0, MIDI_CH_NOTES);
}

bool scaleContains(uint8_t pitchClass, uint8_t scaleMode) {
    static const uint16_t masks[] = {
        0x0FFF, // chromatic
        0b101010110101, // major: 0, 2, 4, 5, 7, 9, 11
        0b010110101101, // natural minor: 0, 2, 3, 5, 7, 8, 10
        0b001010010101  // major pentatonic
    };
    return (masks[min(scaleMode, static_cast<uint8_t>(SCALE_PENTATONIC))] & (1u << pitchClass)) != 0;
}

uint8_t quantizeToScale(uint8_t note) {
    if (controllerSettings.scaleMode == SCALE_OFF) return note;
    for (uint8_t distance = 0; distance < 12; ++distance) {
        const uint8_t candidate = note >= distance ? note - distance : 0;
        const uint8_t relative = (candidate + 12 - controllerSettings.scaleRoot) % 12;
        if (scaleContains(relative, controllerSettings.scaleMode)) return candidate;
    }
    return note;
}

uint8_t chordIntervals(uint8_t intervals[4]) {
    intervals[0] = 0;
    if (controllerSettings.chordMode == CHORD_OFF) return 1;
    intervals[1] = controllerSettings.chordMode == CHORD_MINOR ? 3 : 4;
    intervals[2] = 7;
    if (controllerSettings.chordMode == CHORD_SEVENTH) {
        intervals[3] = 10;
        return 4;
    }
    return 3;
}

uint8_t noteChannels(uint8_t originalNote, uint8_t channels[2]) {
    if (controllerSettings.playMode == PLAY_LAYER) {
        channels[0] = 1; channels[1] = 2;
        return 2;
    }
    channels[0] = controllerSettings.playMode == PLAY_SPLIT && originalNote >= controllerSettings.splitNote ? 2 : 1;
    return 1;
}

void stopArpeggiatorNote() {
    if (!arpNoteIsOn || arpCurrentSlot < 0) return;
    const MidiVoice &voice = arpVoices[arpCurrentSlot].voice;
    sendNote(false, voice.note, voice.channel);
    arpNoteIsOn = false;
    arpCurrentSlot = -1;
}

void clearArpeggiator() {
    stopArpeggiatorNote();
    for (uint8_t index = 0; index < MAX_ARP_VOICES; ++index) arpVoices[index].active = false;
    arpCursor = 0;
}

void addArpeggiatorVoice(uint8_t row, uint8_t col, const MidiVoice &voice) {
    bool hadVoices = false;
    for (uint8_t index = 0; index < MAX_ARP_VOICES; ++index) hadVoices |= arpVoices[index].active;
    for (uint8_t index = 0; index < MAX_ARP_VOICES; ++index) {
        if (!arpVoices[index].active) {
            arpVoices[index] = {true, row, col, voice};
            if (!hadVoices) arpStepAt = millis() - ARP_RATES_MS[controllerSettings.arpRateIndex];
            return;
        }
    }
}

void removeArpeggiatorKey(uint8_t row, uint8_t col) {
    for (uint8_t index = 0; index < MAX_ARP_VOICES; ++index) {
        if (arpVoices[index].active && arpVoices[index].row == row && arpVoices[index].col == col) {
            if (arpCurrentSlot == static_cast<int8_t>(index)) stopArpeggiatorNote();
            arpVoices[index].active = false;
        }
    }
}

void serviceArpeggiator() {
    const unsigned long now = millis();
    if (controllerSettings.arpMode != previousArpMode) {
        clearArpeggiator();
        previousArpMode = controllerSettings.arpMode;
        arpStepAt = now;
    }
    if (controllerSettings.arpMode == ARP_OFF) return;

    if (arpNoteIsOn && static_cast<long>(now - arpGateOffAt) >= 0) stopArpeggiatorNote();
    const uint16_t rate = ARP_RATES_MS[controllerSettings.arpRateIndex];
    if (now - arpStepAt < rate) return;
    arpStepAt = now;

    uint8_t slots[MAX_ARP_VOICES];
    uint8_t count = 0;
    for (uint8_t index = 0; index < MAX_ARP_VOICES; ++index)
        if (arpVoices[index].active) slots[count++] = index;
    if (count == 0) return;

    for (uint8_t i = 1; i < count; ++i) {
        const uint8_t candidate = slots[i];
        int8_t j = i - 1;
        while (j >= 0 && (arpVoices[slots[j]].voice.note > arpVoices[candidate].voice.note ||
               (arpVoices[slots[j]].voice.note == arpVoices[candidate].voice.note &&
                arpVoices[slots[j]].voice.channel > arpVoices[candidate].voice.channel))) {
            slots[j + 1] = slots[j];
            --j;
        }
        slots[j + 1] = candidate;
    }

    uint8_t selected = 0;
    if (controllerSettings.arpMode == ARP_RANDOM) selected = random(count);
    else {
        selected = arpCursor++ % count;
        if (controllerSettings.arpMode == ARP_DOWN) selected = count - 1 - selected;
    }
    arpCurrentSlot = slots[selected];
    const MidiVoice &voice = arpVoices[arpCurrentSlot].voice;
    sendNote(true, voice.note, voice.channel);
    arpNoteIsOn = true;
    arpGateOffAt = now + static_cast<unsigned long>(rate) * controllerSettings.arpGate / 100;
}

// ============================================================
// 2. SYSTÈME DE MENU (LOGIQUE)
// ============================================================
enum SystemState {
    STATE_MENU,
    STATE_DAW,
    STATE_TEST_HARDWARE,
    STATE_INFO
};

SystemState currentState = STATE_MENU;
int menuSelection = 0; // 0 = Start, 1 = Test, 2 = Info
const int MENU_ITEMS = 3;

// Variables pour le menu
long oldMenuEncPos = 0;

// ============================================================
// 3. FONCTIONS GRAPHIQUES
// ============================================================

void drawMenu() {
    rightEye.clearBuffer();
    
    // Titre
    rightEye.setFont(u8g2_font_ncenB10_tr);
    rightEye.drawStr(30, 15, "AZ-1");
    rightEye.drawHLine(0, 18, 128);

    // Options
    rightEye.setFont(u8g2_font_6x12_tr);
    
    // Curseur
    int yStart = 35;
    int h = 12;
    rightEye.drawStr(5, yStart,     menuSelection == 0 ? "> START DAW" : "  START DAW");
    rightEye.drawStr(5, yStart + h, menuSelection == 1 ? "> HARDWARE TEST" : "  HARDWARE TEST");
    rightEye.drawStr(5, yStart + h*2, menuSelection == 2 ? "> INFO / CREDITS" : "  INFO / CREDITS");

    rightEye.sendBuffer();

    // Ecran gauche Logo
    leftEye.clearBuffer();
    leftEye.setFont(u8g2_font_ncenB14_tr);
    leftEye.drawStr(20, 40, "MENU");
    leftEye.sendBuffer();
}

void drawInfo() {
    rightEye.clearBuffer();
    rightEye.setFont(u8g2_font_6x12_tr);
    rightEye.drawStr(0, 10, "AZ-1 CONTROLLER");
    rightEye.drawStr(0, 25, "FW: v1.0 Menu");
    rightEye.drawStr(0, 40, "Dev: Codex & You");
    rightEye.drawStr(0, 60, "[CLICK TO EXIT]");
    rightEye.sendBuffer();
}

// ============================================================
// 4. LE TEST HARDWARE (SÉCURISÉ)
// ============================================================
int8_t encoderButtonIndex(uint8_t row, uint8_t col) {
    if (row != 0) return -1;
    if (col == 9) return 0;
    if (col == 10) return 1;
    if (col == 12) return 2;
    if (col == 13) return 3;
    return -1;
}

void handleEncoderButtonShort(uint8_t index) {
    BranchMenuState &menu = branchMenus[index];
    const bool wasEditing = menu.editing;
    const uint8_t previousSustain = controllerSettings.sustainLatch;
    pendingControllerActions |= activateBranchItem(index, menu, controllerSettings);

    if (index == BRANCH_SYSTEM && menu.item == 1 && wasEditing && !menu.editing) {
        const uint8_t selectedProfile = controllerSettings.profile;
        allNotesOff();
        loadControllerProfile(selectedProfile, controllerSettings);
        controllerSettings.profile = selectedProfile;
        octaveShift = controllerSettings.octave;
    }
    if (index == BRANCH_SOUND && menu.item == 4 &&
        previousSustain != controllerSettings.sustainLatch) {
        sendCC(64, controllerSettings.sustainLatch ? 127 : 0, 1);
        if (controllerSettings.playMode != PLAY_NORMAL)
            sendCC(64, controllerSettings.sustainLatch ? 127 : 0, 2);
    }
    dawDisplayDirty = true;
}

void handleEncoderButtonLong(uint8_t index) {
    BranchMenuState &menu = branchMenus[index];
    if (menu.editing || menu.item != 0) {
        menu.item = 0;
        menu.editing = false;
    } else if (index == BRANCH_SYSTEM) {
        pendingControllerActions |= ACTION_EXIT;
    }
    dawDisplayDirty = true;
}

void changeOctave(int8_t direction) {
    const int8_t next = constrain(octaveShift + direction, MIN_OCTAVE_SHIFT, MAX_OCTAVE_SHIFT);
    if (next == octaveShift) return;
    allNotesOff();
    octaveShift = next;
    controllerSettings.octave = next;
    sendCC(OCTAVE_CHANGE, octaveShift - MIN_OCTAVE_SHIFT, MIDI_CH_CC);
    dawDisplayDirty = true;
}

void processControllerActions() {
    const uint16_t actions = pendingControllerActions;
    pendingControllerActions = ACTION_NONE;
    if (actions == ACTION_NONE) return;

    if (actions & ACTION_PANIC) {
        allNotesOff();
        sendPitchBend(8192, 1);
        sendCC(64, 0, 1);
        sendCC(64, 0, 2);
        sendCC(STOP_BUTTON, 127, MIDI_CH_PANEL);
        sendCC(STOP_BUTTON, 0, MIDI_CH_PANEL);
        controllerSettings.sustainLatch = 0;
    }
    if (actions & ACTION_PLAY) {
        sendCC(PLAY_BUTTON, 127, MIDI_CH_PANEL);
        sendCC(PLAY_BUTTON, 0, MIDI_CH_PANEL);
    }
    if (actions & ACTION_STOP) {
        sendCC(STOP_BUTTON, 127, MIDI_CH_PANEL);
        sendCC(STOP_BUTTON, 0, MIDI_CH_PANEL);
    }
    if (actions & ACTION_RECORD) {
        sendCC(RECORD_BUTTON, 127, MIDI_CH_PANEL);
        sendCC(RECORD_BUTTON, 0, MIDI_CH_PANEL);
    }
    if (actions & ACTION_SAVE) saveControllerProfile(controllerSettings);
    if (actions & ACTION_EXIT) {
        allNotesOff();
        currentState = STATE_MENU;
        keyMenuPressed = false;
        drawMenu();
    }
    dawDisplayDirty = true;
}

void handleMatrixEvent(uint8_t row, uint8_t col, bool pressed) {
    const int code = midiMap[row][col];
    if (code == DUMMY) return;

    const int8_t encoderIndex = encoderButtonIndex(row, col);
    if (encoderIndex >= 0) {
        if (pressed) {
            encoderButtonHeld[encoderIndex] = true;
            encoderButtonPressedAt[encoderIndex] = millis();
        } else if (encoderButtonHeld[encoderIndex]) {
            const unsigned long duration = millis() - encoderButtonPressedAt[encoderIndex];
            encoderButtonHeld[encoderIndex] = false;
            if (duration >= ENCODER_LONG_PRESS_MS) handleEncoderButtonLong(encoderIndex);
            else handleEncoderButtonShort(encoderIndex);
        }
        return;
    }

    if (row >= 3) {
        if (pressed) {
            keyVoiceCount[row][col] = 0;
            const uint8_t root = quantizeToScale(static_cast<uint8_t>(constrain(code + octaveShift * 12, 0, 127)));
            uint8_t intervals[4];
            const uint8_t intervalCount = chordIntervals(intervals);
            uint8_t channels[2];
            const uint8_t channelCount = noteChannels(static_cast<uint8_t>(code), channels);
            for (uint8_t channelIndex = 0; channelIndex < channelCount; ++channelIndex) {
                for (uint8_t intervalIndex = 0; intervalIndex < intervalCount; ++intervalIndex) {
                    if (keyVoiceCount[row][col] >= MAX_KEY_VOICES) break;
                    const uint8_t note = static_cast<uint8_t>(constrain(root + intervals[intervalIndex], 0, 127));
                    MidiVoice &voice = keyVoices[row][col][keyVoiceCount[row][col]++];
                    voice.note = note;
                    voice.channel = channels[channelIndex];
                    if (controllerSettings.arpMode == ARP_OFF) sendNote(true, note, voice.channel);
                    else addArpeggiatorVoice(row, col, voice);
                }
            }
        } else {
            removeArpeggiatorKey(row, col);
            for (uint8_t index = 0; index < keyVoiceCount[row][col]; ++index) {
                const MidiVoice &voice = keyVoices[row][col][index];
                if (controllerSettings.arpMode == ARP_OFF) sendNote(false, voice.note, voice.channel);
            }
            keyVoiceCount[row][col] = 0;
        }
        return;
    }

    if (code == UNDO_BUTTON) {
        if (pressed) {
            allNotesOff();
            const uint8_t profile = controllerSettings.profile;
            loadControllerProfile(profile, controllerSettings);
            controllerSettings.profile = profile;
            octaveShift = controllerSettings.octave;
            dawDisplayDirty = true;
        }
        return;
    }
    if (code == SAVE_BUTTON && pressed) saveControllerProfile(controllerSettings);
    if (code == STOP_BUTTON && pressed && rawState[KEY_ROW_CONTROL][KEY_COL_CONTROL]) {
        pendingControllerActions |= ACTION_PANIC;
        return;
    }

    sendCC(static_cast<uint8_t>(code), pressed ? 127 : 0, MIDI_CH_CC);
}

void drawDawDashboard() {
    if (!dawDisplayDirty || (millis() - lastDawDisplayAt) < DAW_DISPLAY_INTERVAL_MS) return;
    lastDawDisplayAt = millis();
    dawDisplayDirty = false;

    drawDawBranchDashboard(leftEye, rightEye, branchMenus, controllerSettings);
}

void scanMatrix(bool showDiagnostic) {
    bool diagnosticPending = false;
    uint8_t diagnosticRow = 0, diagnosticCol = 0;
    bool diagnosticPressed = false;
    const unsigned long now = millis();

    for (uint8_t r = 0; r < ROW_COUNT; ++r) {
        for (uint8_t rr = 0; rr < ROW_COUNT; ++rr) digitalWrite(rowPins[rr], rr == r ? LOW : HIGH);
        delayMicroseconds(40);
        for (uint8_t c = 0; c < COL_COUNT; ++c) {
            const bool pressed = digitalRead(colPins[c]) == LOW;
            if (pressed != rawState[r][c]) {
                rawState[r][c] = pressed;
                rawChangedAt[r][c] = now;
            }
            if (pressed != prevState[r][c] && (now - rawChangedAt[r][c]) >= KEY_DEBOUNCE_MS) {
                prevState[r][c] = pressed;
                const int code = midiMap[r][c];
                handleMatrixEvent(r, c, pressed);
                diagnosticPending = showDiagnostic;
                diagnosticRow = r;
                diagnosticCol = c;
                diagnosticPressed = pressed;
                if (showDiagnostic) {
                    Serial.print("[KEY] "); Serial.print(pressed ? "DOWN" : "UP");
                    Serial.print(" R"); Serial.print(r); Serial.print(" C"); Serial.print(c);
                    Serial.print(" PIN "); Serial.print(colPins[c]);
                    Serial.print(" CODE "); Serial.println(code);
                }
            }
        }
    }
    for (uint8_t r = 0; r < ROW_COUNT; ++r) digitalWrite(rowPins[r], HIGH);

    if (diagnosticPending) {
        const int code = midiMap[diagnosticRow][diagnosticCol];
        rightEye.clearBuffer();
        rightEye.setFont(u8g2_font_6x12_tr);
        rightEye.drawStr(0, 12, diagnosticPressed ? "KEY DOWN" : "KEY UP");
        rightEye.setCursor(0, 26); rightEye.print("ROW: "); rightEye.print(diagnosticRow);
        rightEye.setCursor(0, 38); rightEye.print("COL: "); rightEye.print(diagnosticCol);
        rightEye.setCursor(0, 50); rightEye.print("PIN: "); rightEye.print(colPins[diagnosticCol]);
        rightEye.setCursor(0, 62); rightEye.print("CODE: "); rightEye.print(code);
        rightEye.sendBuffer();
    }
}

void adjustControllerFeature(uint8_t branch, int delta) {
    const ControllerSettings before = controllerSettings;
    adjustBranchItem(branch, branchMenus[branch].item, delta, controllerSettings);
    const bool noteMappingChanged = before.playMode != controllerSettings.playMode ||
        before.splitNote != controllerSettings.splitNote || before.octave != controllerSettings.octave ||
        before.scaleMode != controllerSettings.scaleMode || before.scaleRoot != controllerSettings.scaleRoot ||
        before.chordMode != controllerSettings.chordMode || before.arpMode != controllerSettings.arpMode;
    if (noteMappingChanged) allNotesOff();
}

void scanEncoders() {
    const long n1 = enc1.read();
    const long n2 = enc2.read();
    const long n3 = enc3.read();
    const long n4 = enc4.read();
    if (n1 != pos1) {
        const long delta = n1 - pos1;
        if (rawState[KEY_ROW_CONTROL][KEY_COL_CONTROL]) changeOctave(delta > 0 ? 1 : -1);
        else if (branchMenus[0].editing && branchMenus[0].item == 0) sendCCRelative(74, delta, MIDI_CH_ENC);
        else if (branchMenus[0].editing) adjustControllerFeature(0, delta);
        else selectBranchItem(branchMenus[0], delta, BRANCH_ITEM_COUNTS[0]);
        octaveShift = controllerSettings.octave;
        pos1 = n1; dawDisplayDirty = true;
    }
    if (n2 != pos2) {
        const long delta = n2 - pos2;
        if (branchMenus[1].editing && branchMenus[1].item == 0) sendCCRelative(71, delta, MIDI_CH_ENC);
        else if (branchMenus[1].editing) adjustControllerFeature(1, delta);
        else selectBranchItem(branchMenus[1], delta, BRANCH_ITEM_COUNTS[1]);
        pos2 = n2; dawDisplayDirty = true;
    }
    if (n3 != pos3) {
        const long delta = n3 - pos3;
        if (branchMenus[2].editing && branchMenus[2].item == 0) sendCCRelative(91, delta, MIDI_CH_ENC);
        else if (branchMenus[2].editing) adjustControllerFeature(2, delta);
        else selectBranchItem(branchMenus[2], delta, BRANCH_ITEM_COUNTS[2]);
        pos3 = n3; dawDisplayDirty = true;
    }
    if (n4 != pos4) {
        const long delta = n4 - pos4;
        if (branchMenus[3].editing && branchMenus[3].item == 0) sendCCRelative(7, delta, MIDI_CH_ENC);
        else if (branchMenus[3].editing) adjustControllerFeature(3, delta);
        else selectBranchItem(branchMenus[3], delta, BRANCH_ITEM_COUNTS[3]);
        pos4 = n4; dawDisplayDirty = true;
    }
}

void runHardwareTest() {
    // A. JOYSTICK & BARRES (Ecran Gauche)
    static int joyPrev = -1;
    int joy = analogRead(JOYSTICK_X_PIN);
    if (abs(joy - joyPrev) > 8) { 
        joyPrev = joy; 
        leftEye.clearBuffer();
        leftEye.setFont(u8g2_font_9x15B_tr);
        leftEye.drawStr(0, 15, "TEST MODE");
        leftEye.drawFrame(0, 30, 128, 20);
        // Inversion de l'axe pour que la barre suive le sens physique souhaité
        leftEye.drawBox(0, 30, map(joy, 0, 1023, 128, 0), 20);
        leftEye.sendBuffer();
    }

    // B. ENCODEURS
    long n1 = enc1.read();
    long n2 = enc2.read();
    long n3 = enc3.read();
    long n4 = enc4.read();

    if (n1 != pos1) { 
        int delta = n1 - pos1;
        pos1 = n1; 
        rightEye.clearBuffer(); rightEye.setFont(u8g2_font_ncenB14_tr);
        rightEye.setCursor(0,40); rightEye.print("ENC 1: "); rightEye.print(n1); rightEye.sendBuffer();
        sendCCRelative(74, delta, MIDI_CH_ENC);
    }
    if (n2 != pos2) { 
        int delta = n2 - pos2;
        pos2 = n2; 
        rightEye.clearBuffer(); rightEye.setFont(u8g2_font_ncenB14_tr);
        rightEye.setCursor(0,40); rightEye.print("ENC 2: "); rightEye.print(n2); rightEye.sendBuffer();
        sendCCRelative(71, delta, MIDI_CH_ENC);
    }
    if (n3 != pos3) { 
        int delta = n3 - pos3;
        pos3 = n3; 
        rightEye.clearBuffer(); rightEye.setFont(u8g2_font_ncenB14_tr);
        rightEye.setCursor(0,40); rightEye.print("ENC 3: "); rightEye.print(n3); rightEye.sendBuffer();
        sendCCRelative(91, delta, MIDI_CH_ENC);
    }
    if (n4 != pos4) { 
        int delta = n4 - pos4;
        pos4 = n4; 
        rightEye.clearBuffer(); rightEye.setFont(u8g2_font_ncenB14_tr);
        rightEye.setCursor(0,40); rightEye.print("ENC 4: "); rightEye.print(n4); rightEye.sendBuffer();
        sendCCRelative(7, delta, MIDI_CH_ENC);
    }

    // C. MATRICE (Scan)
    scanMatrix(true);
    bool exitToMenu = false;
    const bool debouncedMenuPressed = prevState[KEY_ROW_MENU][KEY_COL_MENU];
    if (debouncedMenuPressed && !keyMenuPressed) {
        keyMenuPressed = true;
        keyMenuPressStart = millis();
    }
    if (debouncedMenuPressed && keyMenuPressed && (millis() - keyMenuPressStart) >= 800) exitToMenu = true;
    if (!debouncedMenuPressed) keyMenuPressed = false;

    if (exitToMenu) {
        allNotesOff();
        currentState = STATE_MENU;
        drawMenu();
        return;
    }
}


// ============================================================
// 5. SETUP & LOOP PRINCIPAL
// ============================================================

void setup() {
    Serial.begin(115200);
    // --- DEBUT INTEGRATION TEENSY MAITRE ---
    masterSerial.begin(2000000); // Lien rapide vers le Maître
    // Keep Serial1 MIDI-clean: no ASCII handshake bytes are injected into the
    // stream. USB MIDI remains available when the master is disconnected.
    Serial.println("[MASTER] Serial1 MIDI ready");
    // --- FIN INTEGRATION ---
    loadControllerProfile(0, controllerSettings);
    octaveShift = controllerSettings.octave;
    pinMode(JOYSTICK_X_PIN, INPUT);
    long centerAccumulator = 0;
    for (uint8_t i = 0; i < 32; ++i) {
        centerAccumulator += analogRead(JOYSTICK_X_PIN);
        delay(2);
    }
    joystickCenter = constrain(centerAccumulator / 32, 64, 959);

    // Matrice Init
    for (uint8_t c = 0; c < COL_COUNT; ++c) pinMode(colPins[c], INPUT_PULLUP);
    for (uint8_t r = 0; r < ROW_COUNT; ++r) {
        pinMode(rowPins[r], OUTPUT);
        digitalWrite(rowPins[r], HIGH);
        for (uint8_t c = 0; c < COL_COUNT; ++c) keyVoiceCount[r][c] = 0;
    }
    
    // Ecrans Init
    leftEye.setI2CAddress(0x3C * 2); leftEye.begin();
    rightEye.setI2CAddress(0x3D * 2); rightEye.begin();

    // Avoid a spurious encoder event on the first loop.
    pos1 = enc1.read(); pos2 = enc2.read(); pos3 = enc3.read(); pos4 = enc4.read();
    
    if (controllerSettings.autoStart) {
        currentState = STATE_DAW;
        dawDisplayDirty = true;
    } else {
        drawMenu();
    }
}

void loop() {
    const unsigned long now = millis();
    if (now - lastMidiHeartbeatAt >= MIDI_HEARTBEAT_INTERVAL_MS) {
        // Standard MIDI Active Sensing byte: safe between any MIDI messages and
        // useful for confirming that the one-wire internal link is alive.
        masterSerial.write(0xFE);
        lastMidiHeartbeatAt = now;
    }
    const bool refreshMidiState = (now - lastMidiStateRefreshAt >= MIDI_STATE_REFRESH_MS);
    if (refreshMidiState) lastMidiStateRefreshAt = now;

    // Envoi continu des axes même hors test
    int joyNow = analogRead(JOYSTICK_X_PIN);
    if (abs(joyNow - joystickCenter) <= controllerSettings.joystickDeadzone) joyNow = joystickCenter;
    if (refreshMidiState || lastJoy < 0 || abs(joyNow - lastJoy) > 8) {
        lastJoy = joyNow;
        uint16_t bend;
        if (joyNow == joystickCenter) bend = 8192;
        else if (joyNow < joystickCenter) bend = map(joyNow, 0, joystickCenter - controllerSettings.joystickDeadzone, 16383, 8192);
        else bend = map(joyNow, joystickCenter + controllerSettings.joystickDeadzone, 1023, 8192, 0);
        sendPitchBend(bend, MIDI_CH_NOTES);
        if (controllerSettings.playMode != PLAY_NORMAL) sendPitchBend(bend, 2);
    }
    int modNow = analogRead(VOLUME_POT_PIN);
    if (refreshMidiState || lastMod < 0 || abs(modNow - lastMod) > 8) {
        lastMod = modNow;
        uint8_t ccVal = map(modNow, 0, 1023, 0, 127);
        sendCC(1, ccVal, MIDI_CH_NOTES);
        if (controllerSettings.playMode != PLAY_NORMAL) sendCC(1, ccVal, 2);
    }
    
    // --- MODE MENU ---
    if (currentState == STATE_MENU) {
        // 1. Navigation avec ENCODEUR 3 (31, 32)
        long newPos = enc3.read() / 4; // Divisé par 4 pour la sensibilité
        if (newPos != oldMenuEncPos) {
            if (newPos > oldMenuEncPos) menuSelection++;
            else menuSelection--;
            
            // Boucle du menu
            if (menuSelection >= MENU_ITEMS) menuSelection = 0;
            if (menuSelection < 0) menuSelection = MENU_ITEMS - 1;
            
            oldMenuEncPos = newPos;
            drawMenu();
        }

        // 2. Validation via la touche dédiée (Row0/Col13) : clic court pour entrer
        bool validate = false;
        for (uint8_t r = 0; r < ROW_COUNT; ++r) {
            digitalWrite(rowPins[r], LOW);
            delayMicroseconds(20);
            for (uint8_t c = 0; c < COL_COUNT; ++c) {
                const bool pressed = (digitalRead(colPins[c]) == LOW);
                if (r == KEY_ROW_MENU && c == KEY_COL_MENU) {
                    if (pressed && !keyMenuPressed) {
                        keyMenuPressed = true;
                        keyMenuPressStart = millis();
                    }
                    if (!pressed && keyMenuPressed) {
                        unsigned long dur = millis() - keyMenuPressStart;
                        if (dur < 800) {
                            validate = true;
                        }
                        keyMenuPressed = false;
                    }
                }
            }
            digitalWrite(rowPins[r], HIGH);
        }

        if (validate) {
            if (menuSelection == 0) {
                // START DAW
                currentState = STATE_DAW;
                keyMenuPressed = false;
                dawDisplayDirty = true;
                lastDawDisplayAt = 0;
            }
            else if (menuSelection == 1) {
                // START TEST
                currentState = STATE_TEST_HARDWARE;
                leftEye.clearBuffer(); leftEye.drawStr(0, 30, "TEST STARTED"); leftEye.sendBuffer();
                rightEye.clearBuffer(); rightEye.drawStr(0, 30, "RESET TO EXIT"); rightEye.sendBuffer();
                delay(1000);
            }
            else if (menuSelection == 2) {
                // INFO
                currentState = STATE_INFO;
                drawInfo();
            }
        }
    }
    
    // --- MODE DAW : scan MIDI permanent, sans rafraichissement OLED bloquant ---
    else if (currentState == STATE_DAW) {
        scanMatrix(false);
        scanEncoders();
        serviceArpeggiator();
        processControllerActions();
        if (currentState == STATE_DAW) drawDawDashboard();
    }

    // --- MODE INFO ---
    else if (currentState == STATE_INFO) {
        // Appui long sur la touche dédiée (Row0/Col13) pour sortir
        bool exitInfo = false;
        for (uint8_t r = 0; r < ROW_COUNT; ++r) {
            for (uint8_t rr = 0; rr < ROW_COUNT; ++rr) digitalWrite(rowPins[rr], rr == r ? LOW : HIGH);
            delayMicroseconds(20);
            for (uint8_t c = 0; c < COL_COUNT; ++c) {
                const bool pressed = (digitalRead(colPins[c]) == LOW);
                if (r == KEY_ROW_MENU && c == KEY_COL_MENU) {
                    if (pressed && !keyMenuPressed) {
                        keyMenuPressed = true;
                        keyMenuPressStart = millis();
                    }
                    if (pressed && keyMenuPressed && (millis() - keyMenuPressStart) >= 800) {
                        exitInfo = true;
                    }
                    if (!pressed && keyMenuPressed) {
                        keyMenuPressed = false;
                    }
                }
            }
            digitalWrite(rowPins[r], HIGH);
        }
        if (exitInfo) {
            currentState = STATE_MENU;
            drawMenu();
        }
    }

    // --- MODE TEST ---
    else if (currentState == STATE_TEST_HARDWARE) {
        runHardwareTest();
        // Appuie sur RESET physique pour quitter le test
    }
}
