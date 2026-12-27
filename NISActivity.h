#pragma once

// --- Scene loading screen ([Display] NISLoadingScreen) ---
// NISActivity::Load: PC puts the loading screen up while an intro, countdown, arrest or ending scene loads. GVR only does it with -forceFE (_ArgManager_ForceFE),
// so the last frame stayed on the screen until the scene was ready.
#define NISACTIVITY_LOAD_FORCEFE_JZ ADDR(0x709374) // jz, 2 bytes
