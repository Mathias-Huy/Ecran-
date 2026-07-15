#pragma once

namespace wifi_manager {

// First boot (or after reset_and_restart): opens a WiFi AP named
// "EcranDashboard-Setup" with a captive portal to enter WiFi credentials
// plus the Hue/companion settings (saved via config_store). Subsequent
// boots reconnect automatically using the stored WiFi credentials.
// Blocks until connected.
void connect();

bool is_connected();

// Wipes stored WiFi credentials and reboots into the captive portal.
void reset_and_restart();

} // namespace wifi_manager
