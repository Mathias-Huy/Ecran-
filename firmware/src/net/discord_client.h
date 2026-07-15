#pragma once

namespace discord_client {

enum class Action {
    ToggleMute,
    ToggleDeafen,
    Disconnect,
};

// Sends the action to the PC companion app. Returns false on network error
// or non-2xx response.
bool send(Action action);

} // namespace discord_client
