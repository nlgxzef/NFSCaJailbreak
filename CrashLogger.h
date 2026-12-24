#pragma once

#include "InGameFunctions.h"

// Crash logger: writes the exception, faulting address, registers, stack and the modules of the stack's return addresses to NFSCaJailbreak_crash.log (each address and stack pointer once)
struct CrashLoggerException
{
	EXCEPTION_RECORD Record;
	CONTEXT Context;
	DWORD Stack[512];
	int StackSize;
};

void CrashLogger_Write(const char* Title, CrashLoggerException* e);
void CrashLogger_Save(CrashLoggerException* e, EXCEPTION_POINTERS* Info);
LONG CALLBACK CrashLogger_Handler(EXCEPTION_POINTERS* Info);
