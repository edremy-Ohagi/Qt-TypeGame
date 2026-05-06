param(
	[string]$ReportPath = "build\vs2019-x64\cppcheck-report.txt"
)

$ErrorActionPreference = "Stop"

if (-not (Get-Command cppcheck -ErrorAction SilentlyContinue)) {
	throw "cppcheck was not found on PATH."
}

$reportDirectory = Split-Path -Parent $ReportPath
if ($reportDirectory -and -not (Test-Path $reportDirectory)) {
	New-Item -ItemType Directory -Path $reportDirectory | Out-Null
}

$arguments = @(
	"--enable=warning,performance,portability",
	"--std=c++17",
	"--language=c++",
	"--inline-suppr",
	"--error-exitcode=2",
	"--suppress=missingIncludeSystem",
	"--suppress=syntaxError:src\app\application.cc",
	"--suppress=syntaxError:tests\unit\app_compat_test.cc",
	"--suppress=unknownMacro:tests\unit\apple_model_test.cc",
	"--suppress=unknownMacro:tests\unit\apple_view_test.cc",
	"--suppress=unknownMacro:tests\unit\common_core_test.cc",
	"--suppress=unknownMacro:tests\unit\space_model_test.cc",
	"--suppress=unknownMacro:tests\unit\space_view_test.cc",
	"-I",
	"src",
	"src",
	"tests\unit"
)

& cppcheck @arguments 2> $ReportPath
$exitCode = $LASTEXITCODE
if (Test-Path $ReportPath) {
	Get-Content -Path $ReportPath
}
exit $exitCode
