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
	"--quiet",
	"--enable=warning,performance,portability",
	"--std=c++17",
	"--language=c++",
	"--inline-suppr",
	"--error-exitcode=2",
	"--suppress=missingIncludeSystem",
	"-DQT_VERSION=0x050F00",
	"-DQT_VERSION_CHECK(a,b,c)=((a<<16)|(b<<8)|(c))",
	"-Dslots=",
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
