#pragma once

inline int(__thiscall* CAnimScene_UpdateTime)(void* AnimScene, float TimeStep) = (int(__thiscall*)(void*, float))ADDR(0x44BEC0); // (0x45E690)

inline injector::hook_back<decltype(CAnimScene_UpdateTime)> hb_CAnimScene_UpdateTime;
int __fastcall CAnimScene_UpdateTime_Hook(void* AnimScene, void*, float TimeStep);

// 0x44BEC0 (CAnimScene::UpdateTime, 4 references)
inline const GameAddress CAnimScene_UpdateTime_Calls[] =
{
	0x44D0A4, // CAnimDriverManager::Service
	0x44D233, // CAnimPlayer::UpdateTime
	0x7048FD, // NISActivity::UpdatePlaying
	0x709EF7, // NISActivity::OnTask
};
