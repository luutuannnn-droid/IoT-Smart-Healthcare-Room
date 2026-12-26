// ===================================================================
// alarm_manager.h - Cảnh báo tầng 1 tại chỗ (Còi, LED) & nút BOOT (Snooze/SOS)
// ===================================================================
#pragma once

#include "app_state.h"

void alarmInit();
void setOutputs(bool ledOn, bool buzzOn);
void handleBootButton();
void updateAlarm();
