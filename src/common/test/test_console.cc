#include "common/test/test_console.h"

#include <QtGlobal>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <cstdio>
#include <windows.h>
#endif

namespace typegame {

void EnsureTestConsole()
{
#ifdef Q_OS_WIN
	const HANDLE currentStdout = GetStdHandle(STD_OUTPUT_HANDLE);
	if (currentStdout != nullptr && currentStdout != INVALID_HANDLE_VALUE
		&& GetFileType(currentStdout) != FILE_TYPE_UNKNOWN)
	{
		return;
	}

	const BOOL attached = AttachConsole(ATTACH_PARENT_PROCESS);
	if (!attached && GetLastError() != ERROR_ACCESS_DENIED)
	{
		AllocConsole();
	}

	FILE *pStream = nullptr;
	freopen_s(&pStream, "CONOUT$", "w", stdout);
	freopen_s(&pStream, "CONOUT$", "w", stderr);
	freopen_s(&pStream, "CONIN$", "r", stdin);
#endif
}

} // namespace typegame
