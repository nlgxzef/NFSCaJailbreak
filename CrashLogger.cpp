#include "stdafx.h"
#include "CrashLogger.h"
#include "FEObject.h"
#include "FEPackage.h"

// Diagnostic for crashes in FE drawing: the FE object cFEngRender::RenderObject last drew from its cached polys, and the package being drawn
static FEObject* LastCachedFEObject;
static bool InCrashLogger;

enum : DWORD { ASM_52F520 = ADDR(0x52F520) };
// 0x558BFE (cFEngRender::RenderObject, call cFEngRender::RenderPolyBatch): EDI is the FE object
__declspec(naked) void cFEngRender_RenderObject_RenderPolyBatch_Stub()
{
	__asm
	{
		mov LastCachedFEObject, edi
		mov eax, ASM_52F520 // cFEngRender::RenderPolyBatch
		jmp eax
	}
}

static void CrashLogger_WriteFE(FILE* f)
{
	FEPackage* Package = *(FEPackage**)ADDR(0xA0B2CC); // Set by cFEngGameInterface::BeginPackageRendering
	if (Package && !IsBadReadPtr(Package, sizeof(FEPackage)))
		fprintf(f, "\nFE package drawn: %08X %s", Package->nameHash, Package->name && !IsBadStringPtrA(Package->name, 64) ? Package->name : "?");
	FEObject* Object = LastCachedFEObject;
	if (Object && !IsBadReadPtr(Object, sizeof(FEObject)))
		fprintf(f, "\nLast FE object drawn from its cached polys: %08X type %d hash %08X name %s handle %08X flags %08X cached %08X", (DWORD)Object, Object->Type, Object->NameHash,
			Object->pName && !IsBadStringPtrA(Object->pName, 64) ? Object->pName : "?", Object->Handle, Object->Flags, (DWORD)Object->Cached);
}

void CrashLogger_Write(const char* Title, CrashLoggerException* e)
{
	FILE* f = nullptr;
	if (fopen_s(&f, (CurrentWorkingDirectory / "NFSCaJailbreak_crash.log").string().c_str(), "a") || !f) return;

	DWORD Code = e->Record.ExceptionCode;
	CONTEXT* c = &e->Context;
	SYSTEMTIME t;
	GetLocalTime(&t);
	fprintf(f, "%04d-%02d-%02d %02d:%02d:%02d %sException %08X at %08X", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, Title, Code, c->Eip);
	if (Code == EXCEPTION_ACCESS_VIOLATION)
		fprintf(f, " (%s %08X)", e->Record.ExceptionInformation[0] ? "write" : "read", (DWORD)e->Record.ExceptionInformation[1]);
	fprintf(f, "\nEAX=%08X EBX=%08X ECX=%08X EDX=%08X ESI=%08X EDI=%08X EBP=%08X ESP=%08X\nStack:", c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp);
	for (int i = 0; i < 48 && i < e->StackSize; i++)
		fprintf(f, "%s%08X", i % 8 ? " " : "\n  ", e->Stack[i]);

	// Modules of the faulting address and of the stack values that point into code
	fprintf(f, "\nModules:");
	int NumModules = 0;
	for (int i = -1; i < e->StackSize && NumModules < 32; i++)
	{
		DWORD Address = i < 0 ? c->Eip : e->Stack[i];
		HMODULE Module = NULL;
		if (!Address || !GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)Address, &Module) || !Module) continue;
		if (Address - (DWORD)Module < 0x1000) continue; // Header, not code
		char Path[MAX_PATH];
		if (!GetModuleFileNameA(Module, Path, MAX_PATH)) continue;
		const char* Name = strrchr(Path, '\\');
		fprintf(f, "\n  %08X = %s+%X", Address, Name ? Name + 1 : Path, Address - (DWORD)Module);
		NumModules++;
	}
	CrashLogger_WriteFE(f);
	fprintf(f, "\n\n");
	fclose(f);
}

void CrashLogger_Save(CrashLoggerException* e, EXCEPTION_POINTERS* Info)
{
	e->Record = *Info->ExceptionRecord;
	e->Context = *Info->ContextRecord;
	DWORD* Stack = (DWORD*)Info->ContextRecord->Esp;
	e->StackSize = 0;
	while (e->StackSize < 512 && !IsBadReadPtr(Stack + e->StackSize, 4))
	{
		e->Stack[e->StackSize] = Stack[e->StackSize];
		e->StackSize++;
	}
}

LONG CALLBACK CrashLogger_Handler(EXCEPTION_POINTERS* Info)
{
	static DWORD LoggedAddresses[64][2];
	static int NumLogged = 0;

	DWORD Code = Info->ExceptionRecord->ExceptionCode;
	// Every exception but debugger messages (thread names, OutputDebugString), crashes aren't always access violations
	if (Code == 0x406D1388 || Code == 0x40010006 || Code == 0x4001000A || Code == DBG_PRINTEXCEPTION_C)
		return EXCEPTION_CONTINUE_SEARCH;

	if (InCrashLogger) return EXCEPTION_CONTINUE_SEARCH; // IsBadReadPtr's own exceptions

	CONTEXT* c = Info->ContextRecord;
	for (int i = 0; i < NumLogged; i++)
		if (LoggedAddresses[i][0] == c->Eip && LoggedAddresses[i][1] == c->Esp) return EXCEPTION_CONTINUE_SEARCH;
	if (NumLogged >= 64) return EXCEPTION_CONTINUE_SEARCH;
	LoggedAddresses[NumLogged][0] = c->Eip;
	LoggedAddresses[NumLogged++][1] = c->Esp;

	static CrashLoggerException e; // Static: too big for the stack of a stack overflow
	InCrashLogger = true;
	CrashLogger_Save(&e, Info);
	CrashLogger_Write("", &e);
	InCrashLogger = false;
	return EXCEPTION_CONTINUE_SEARCH;
}
