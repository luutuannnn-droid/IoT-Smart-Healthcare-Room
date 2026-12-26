// ===================================================================
// storage_nvs.h - Lưu và nạp ngưỡng cảnh báo trong bộ nhớ Flash NVS
// ===================================================================
#pragma once

#include "app_state.h"

void loadLimitsFromNvs();
void saveLimitsToNvs(const Limits& l);
