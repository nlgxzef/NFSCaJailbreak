#pragma once

// Headlight colours: PS3 sets cvHeadlight1Colour and cvHeadlight2Colour (eEffect::SetTransform, eEffect_WORLDNORMALMAP::Start);
// PC and arcade register both shader parameters but never set them. They're set with the headlight textures each frame here.
inline void(__thiscall* eEffect_SetHeadlightParams)(void* Effect) = (void(__thiscall*)(void*))ADDR(0x6C85C0); // Headlight textures and positions (PC: 0x713CA0)
#define EEFFECT_D3DX_EFFECT 0x44            // ID3DXEffect*
#define EEFFECT_PARAMS 0x70                 // Parameter handles, 40 bytes each, in ShaderLib::Init's order
#define EEFFECT_PARAM_SIZE 40

inline injector::hook_back<decltype(eEffect_SetHeadlightParams)> hb_eEffect_SetHeadlightParams;
void __fastcall eEffect_SetHeadlightParams_Hook(void* Effect, void*);
