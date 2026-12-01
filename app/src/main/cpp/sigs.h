#pragma once
struct Sig { const char* name; const char* hex; const char* mask; };

static const Sig SIGS[] = {
    {"hologram", "FD 7B BD A9 F5 03 00 AA F4 4F 02 A9", "xxxxxxxxxxxxxxxx"},
    {"headshot", "FD 7B BF A9 F6 57 02 A9 F4 4F 03 A9", "xxxxxxxxxxxxxxxx"},
    {"ghost",    "FF 03 01 D1 FD 7B 04 A9 FD 03 00 91", "xxxxxxxxxxxxxxxx"},
    {"antiban",  "FD 7B BD A9 F6 57 BD A9 F4 4F BE A9", "xxxxxxxxxxxxxxxx"},
};
