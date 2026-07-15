#include "config_store.h"

#include <Preferences.h>

namespace config_store {

namespace {

const char *kNamespace = "dashboard";

String get_string(const char *key) {
    Preferences prefs;
    prefs.begin(kNamespace, /*read_only=*/true);
    String value = prefs.getString(key, "");
    prefs.end();
    return value;
}

void set_string(const char *key, const String &value) {
    Preferences prefs;
    prefs.begin(kNamespace, /*read_only=*/false);
    prefs.putString(key, value);
    prefs.end();
}

} // namespace

String hue_bridge_ip() { return get_string("hue_ip"); }
String hue_api_key() { return get_string("hue_key"); }
String companion_ip() { return get_string("comp_ip"); }
uint16_t companion_port() {
    String value = get_string("comp_port");
    return value.isEmpty() ? 5005 : static_cast<uint16_t>(value.toInt());
}
String companion_token() { return get_string("comp_token"); }

void set_hue_bridge_ip(const String &value) { set_string("hue_ip", value); }
void set_hue_api_key(const String &value) { set_string("hue_key", value); }
void set_companion_ip(const String &value) { set_string("comp_ip", value); }
void set_companion_port(uint16_t value) { set_string("comp_port", String(value)); }
void set_companion_token(const String &value) { set_string("comp_token", value); }

bool is_configured() {
    return !hue_bridge_ip().isEmpty() && !hue_api_key().isEmpty() &&
           !companion_ip().isEmpty() && !companion_token().isEmpty();
}

} // namespace config_store
