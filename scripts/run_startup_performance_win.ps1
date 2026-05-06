param(
	[string]$BuildDir = "build\vs2019-x64",
	[string]$Config = "Release",
	[int]$Iterations = 5,
	[string]$ScaleFactor = "1",
	[int]$BudgetMs = 200
)

$ErrorActionPreference = "Stop"

$resolvedBuildDir = Resolve-Path $BuildDir
$testExe = Join-Path $resolvedBuildDir "$Config\app_compat_test.exe"
if (-not (Test-Path $testExe)) {
	throw "app_compat_test was not found at $testExe. Build it first."
}

$env:QT_SCALE_FACTOR = $ScaleFactor
$env:QT_AUTO_SCREEN_SCALE_FACTOR = "0"
$env:QT_ENABLE_HIGHDPI_SCALING = "1"

$maxConstructionMs = 0
$maxExposeMs = 0
$measurements = @()

for ($index = 1; $index -le $Iterations; ++$index) {
	$logPath = Join-Path $env:TEMP "typegame-startup-$PID-$index.txt"
	& $testExe -o "$logPath,txt" -v1 mainWindowStartsWithinBudget | Out-Null
	$exitCode = $LASTEXITCODE
	$logText = Get-Content -Path $logPath -Raw
	Remove-Item -Path $logPath -Force -ErrorAction SilentlyContinue

	if ($exitCode -ne 0) {
		Write-Host $logText
		exit $exitCode
	}

	$match = [regex]::Match($logText,
		"MainWindow construction completed in (?<construction>\d+) ms; first expose completed in (?<expose>\d+) ms")
	if (-not $match.Success) {
		Write-Host $logText
		throw "Could not parse startup timing output."
	}

	$constructionMs = [int]$match.Groups["construction"].Value
	$exposeMs = [int]$match.Groups["expose"].Value
	$maxConstructionMs = [Math]::Max($maxConstructionMs, $constructionMs)
	$maxExposeMs = [Math]::Max($maxExposeMs, $exposeMs)
	$measurements += [PSCustomObject]@{
		Iteration = $index
		ConstructionMs = $constructionMs
		FirstExposeMs = $exposeMs
	}
}

$measurements | Format-Table -AutoSize
Write-Host "Max construction: $maxConstructionMs ms"
Write-Host "Max first expose: $maxExposeMs ms"
Write-Host "Budget: $BudgetMs ms"

if ($maxConstructionMs -gt $BudgetMs -or $maxExposeMs -gt $BudgetMs) {
	exit 1
}
