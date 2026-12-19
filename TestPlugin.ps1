param(
    [Parameter(Mandatory = $true)]
    [string]$EngineRoot
)

$ErrorActionPreference = 'Stop'
$project = Join-Path $PSScriptRoot 'BalancerDemo.uproject'
$build = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$logDirectory = Join-Path $PSScriptRoot 'Saved\Logs'
New-Item -ItemType Directory -Path $logDirectory -Force | Out-Null
$log = Join-Path $logDirectory ('Tests-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '.log')

& $build BalancerDemoEditor Win64 Development $project -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& $editor $project '-ExecCmds=Automation RunTests ProgressionBalancer;Quit' "-abslog=$log" -unattended -nullrhi -nosplash -nosound | Out-Null
$editorExit = $LASTEXITCODE
if (!(Test-Path $log)) { throw 'Editor did not produce a test log.' }
$tests = Select-String -LiteralPath $log -Pattern 'Test Completed\. Result=\{(\w+)\}.*Path=\{(ProgressionBalancer\.[^}]+)\}'
$failed = 0
foreach ($test in $tests)
{
    $match = $test.Matches[0]
    $name = $match.Groups[2].Value
    if ($match.Groups[1].Value -eq 'Success')
    {
        Write-Host "PASS $name" -ForegroundColor Green
    }
    else
    {
        Write-Host "FAIL $name" -ForegroundColor Red
        $failed++
    }
}
if ($editorExit -ne 0 -or $failed -gt 0 -or $tests.Count -eq 0)
{
    Write-Host "See $log" -ForegroundColor Yellow
    exit 1
}
Write-Host "$($tests.Count) passed, 0 failed. Log: $log"
