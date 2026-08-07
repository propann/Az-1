#ifndef TOTEM_MENU_UI_H
#define TOTEM_MENU_UI_H

#include <U8g2lib.h>

enum MenuBranch : uint8_t {
    BRANCH_PERFORMANCE,
    BRANCH_SOUND,
    BRANCH_SEQUENCER,
    BRANCH_SYSTEM
};

inline void drawDawBranchDashboard(U8G2 &leftEye, U8G2 &rightEye,
                                   MenuBranch activeBranch, int8_t octaveShift) {
    leftEye.clearBuffer();
    leftEye.setFont(u8g2_font_6x12_tr);
    leftEye.drawStr(0, 11, "ENC1 PERFORMANCE");
    leftEye.setCursor(0, 28); leftEye.print(activeBranch == BRANCH_PERFORMANCE ? "> " : "  ");
    leftEye.print("OCTAVE "); if (octaveShift >= 0) leftEye.print('+'); leftEye.print(octaveShift);
    leftEye.drawStr(0, 47, "ENC2 SOUND");
    leftEye.drawStr(0, 62, "CC74 / CC71");
    leftEye.sendBuffer();

    rightEye.clearBuffer();
    rightEye.setFont(u8g2_font_6x12_tr);
    rightEye.drawStr(0, 11, "ENC3 SEQUENCER");
    rightEye.drawStr(0, 28, "CC91");
    rightEye.drawStr(0, 47, "ENC4 SYSTEM");
    rightEye.setCursor(0, 62);
    rightEye.print(activeBranch == BRANCH_SYSTEM ? "> HOLD: MENU" : "  HOLD: MENU");
    rightEye.sendBuffer();
}

#endif
