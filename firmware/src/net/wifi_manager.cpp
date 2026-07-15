#include "wifi_manager.h"

#include <WiFi.h>
#include <WiFiManager.h>

#include "config_store.h"

namespace wifi_manager {

namespace {

bool g_should_save = false;

void on_save() {
    g_should_save = true;
}

} // namespace

void connect() {
    WiFiManager wm;

    // Buffers must outlive wm.autoConnect(); WiFiManagerParameter copies
    // the default value in, but getValue() reads from its own storage.
    String hue_ip = config_store::hue_bridge_ip();
    String hue_key = config_store::hue_api_key();
    String comp_ip = config_store::companion_ip();
    String comp_port = String(config_store::companion_port());
    String comp_token = config_store::companion_token();

    WiFiManagerParameter p_hue_ip("hue_ip", "IP du pont Hue", hue_ip.c_str(), 16);
    WiFiManagerParameter p_hue_key("hue_key", "Cle API Hue", hue_key.c_str(), 48);
    WiFiManagerParameter p_comp_ip("comp_ip", "IP du PC (companion Discord)", comp_ip.c_str(), 16);
    WiFiManagerParameter p_comp_port("comp_port", "Port companion (defaut 5005)", comp_port.c_str(), 6);
    WiFiManagerParameter p_comp_token("comp_token", "Token partage companion", comp_token.c_str(), 64);

    wm.addParameter(&p_hue_ip);
    wm.addParameter(&p_hue_key);
    wm.addParameter(&p_comp_ip);
    wm.addParameter(&p_comp_port);
    wm.addParameter(&p_comp_token);
    wm.setSaveConfigCallback(on_save);
    wm.setConfigPortalTimeout(180);

    // Opens "EcranDashboard-Setup" AP + captive portal if no stored WiFi
    // credentials work; otherwise reconnects straight away.
    wm.autoConnect("EcranDashboard-Setup");

    if (g_should_save) {
        config_store::set_hue_bridge_ip(p_hue_ip.getValue());
        config_store::set_hue_api_key(p_hue_key.getValue());
        config_store::set_companion_ip(p_comp_ip.getValue());
        config_store::set_companion_port(static_cast<uint16_t>(String(p_comp_port.getValue()).toInt()));
        config_store::set_companion_token(p_comp_token.getValue());
    }
}

bool is_connected() {
    return WiFi.status() == WL_CONNECTED;
}

void reset_and_restart() {
    WiFiManager wm;
    wm.resetSettings();
    ESP.restart();
}

} // namespace wifi_manager
