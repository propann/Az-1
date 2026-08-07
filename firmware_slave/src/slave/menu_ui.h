#ifndef AZ1_MENU_UI_H
#define AZ1_MENU_UI_H

#include <U8g2lib.h>
#include "controller_features.h"

enum MenuBranch : uint8_t {
    BRANCH_PERFORMANCE,
    BRANCH_SOUND,
    BRANCH_SEQUENCER,
    BRANCH_SYSTEM
};

inline void drawEncoderBranch(U8G2 &display, uint8_t branch, uint8_t encoder,
                              uint8_t y, const BranchMenuState &menu,
                              const ControllerSettings &settings) {
    char value[16];
    branchItemValue(value, sizeof(value), branch, menu.item, settings);
    display.setFont(u8g2_font_5x8_tr);
    display.setCursor(0, y + 8);
    display.print(menu.editing ? "*" : ">");
    display.print("E"); display.print(encoder); display.print(" ");
    display.print(branchItemName(branch, menu.item));
    display.setFont(u8g2_font_6x12_tr);
    display.setCursor(8, y + 23);
    display.print(value);
}

inline void drawDawBranchDashboard(U8G2 &leftEye, U8G2 &rightEye,
                                   const BranchMenuState menus[4],
                                   const ControllerSettings &settings) {
    leftEye.clearBuffer();
    drawEncoderBranch(leftEye, BRANCH_PERFORMANCE, 1, 0, menus[0], settings);
    leftEye.drawHLine(0, 31, 128);
    drawEncoderBranch(leftEye, BRANCH_SOUND, 2, 32, menus[1], settings);
    leftEye.sendBuffer();

    rightEye.clearBuffer();
    drawEncoderBranch(rightEye, BRANCH_SEQUENCER, 3, 0, menus[2], settings);
    rightEye.drawHLine(0, 31, 128);
    drawEncoderBranch(rightEye, BRANCH_SYSTEM, 4, 32, menus[3], settings);
    rightEye.sendBuffer();
}

#endif
