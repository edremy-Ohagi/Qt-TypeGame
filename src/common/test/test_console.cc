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
	const errno_t stdoutResult = freopen_s(&pStream, "CONOUT$", "w", stdout);
	const errno_t stderrResult = freopen_s(&pStream, "CONOUT$", "w", stderr);
	const errno_t stdinResult = freopen_s(&pStream, "CONIN$", "r", stdin);
	Q_UNUSED(stdoutResult);
	Q_UNUSED(stderrResult);
	Q_UNUSED(stdinResult);
#endif
}

} // namespace typegame
