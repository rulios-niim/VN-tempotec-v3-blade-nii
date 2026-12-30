#include "ota_auto.h"

// Online/OTA firmware checks are disabled in VN-sonix-tempotec-v1 so the
// device never checks upstream releases or overwrites this fork.
void ota_auto_init(void) {}
void ota_auto_link_online(void) {}
void ota_auto_release_taken(void) {}
bool ota_auto_enabled(void) { return false; }
void ota_auto_set_enabled(bool on) { (void)on; }
