#pragma once

#define ONLINEXPUNLOCKS_GETLEVEL ADDR(0x4893D1) // push DAL_STATSMETRICS_ONLINE_XP_LEVEL, call DALManager GetInt (8 bytes)
#define ONLINEXPUNLOCKS_CHYRON_1 ADDR(0x48958A) // FeChyron::Summon, the level has a reward
#define ONLINEXPUNLOCKS_CHYRON_2 ADDR(0x4895B9) // FeChyron::Summon, it doesn't
inline void(__cdecl* OnlineXPUnlocks_ProcessOnlineXPLevel)() = (void(__cdecl*)())ADDR(0x489390);
void __fastcall OnlineXPUnlocks_GetLevel_Hook(void* StatsMetrics, void*, int* Value, int Arg1, int Arg2, int Arg3);
