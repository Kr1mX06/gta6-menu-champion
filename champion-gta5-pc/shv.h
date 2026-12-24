/* shv.h - fonctions exportees par ScriptHookV.dll (shv.def relie ces noms simples aux noms C++ de la DLL). */
#ifndef SHV_H
#define SHV_H
#include <windows.h>
#include <stdint.h>
__declspec(dllimport) void scriptRegister(HMODULE m, void (*fn)(void));
__declspec(dllimport) void scriptUnregister(HMODULE m);
__declspec(dllimport) void scriptWait(DWORD ms);
__declspec(dllimport) void nativeInit(uint64_t hash);
__declspec(dllimport) void nativePush64(uint64_t v);
__declspec(dllimport) uint64_t *nativeCall(void);

__declspec(dllimport) int worldGetAllVehicles(int *arr, int n);
__declspec(dllimport) int worldGetAllPeds(int *arr, int n);
#endif
