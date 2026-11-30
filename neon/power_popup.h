#pragma once

// ---- charging popups ----------------------------------------------------
// When the power state changes (and stays changed for 2 s), wake the screen
// and say what is going on. Plugged in but not charging usually means the
// switch is off - unless the battery was already full.

enum Power { P_BATTERY, P_CHARGING, P_USB_IDLE };
Power powerShown = P_BATTERY, powerSeen = P_BATTERY;
uint32_t powerSince = 0, popupAt = 0;
bool popupFull = false;

Power powerNow() { return !onUsb ? P_BATTERY : battCharging() ? P_CHARGING : P_USB_IDLE; }

void powerUpdate() {
  if (!bootChecked) return;               // battery state not known yet
  Power p = powerNow();
  if (p != powerSeen) { powerSeen = p; powerSince = millis(); }
  if (p != powerShown && millis() - powerSince > 2000) {
    powerShown = p;
    if (p != P_BATTERY) {
      popupAt = millis();
      popupFull = lastBattPct >= 95;
      activity();
    }
  }
}

void drawPowerPopup(uint32_t t) {
  if (!popupAt || t - popupAt > 4000 || powerShown == P_BATTERY) return;
  bool charging = powerShown == P_CHARGING;
  uint16_t c = charging ? CYAN : popupFull ? GREEN : YELLOW;
  gfx->fillRoundRect(40, 70, 160, 100, 18, RGB(10, 6, 26));
  gfx->drawRoundRect(40, 70, 160, 100, 18, c);
  gfx->drawRoundRect(38, 68, 164, 104, 20, dim(c, 90));
  char b[16];
  snprintf(b, sizeof b, "%d%%", battPct());
  if (charging) {
    // big bolt
    gfx->fillTriangle(124, 80, 104, 116, 120, 114, YELLOW);
    gfx->fillTriangle(116, 112, 136, 110, 112, 146, YELLOW);
    glowText("CHARGING", 120, 150, 2, c);
  } else if (popupFull) {
    glowText("FULLY", 120, 90, 3, c);
    glowText("CHARGED", 120, 120, 2, c);
    textC(b, 120, 148, 1, dim(c, 200));
  } else {
    glowText("NOT", 120, 82, 2, c);
    glowText("CHARGING", 120, 104, 2, c);
    if ((t / 500) % 2) glowText("SWITCH ON?", 120, 136, 2, MAGENTA);
  }
}

