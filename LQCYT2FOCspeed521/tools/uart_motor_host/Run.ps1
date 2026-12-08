param([switch]$Test, [switch]$BuildOnly, [switch]$Package)

$ErrorActionPreference = 'Stop'
if ($Package -and ($Test -or $BuildOnly)) {
    throw 'Use -Package without -Test or -BuildOnly.'
}
$compiler = 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (-not (Test-Path -LiteralPath $compiler)) {
    throw 'Windows .NET Framework C# compiler csc.exe was not found.'
}
$outputDir = if ($Package) { $PSScriptRoot } else { Join-Path $env:TEMP 'LQ_UART_MotorHost' }
if (-not $Package) { New-Item -ItemType Directory -Path $outputDir -Force | Out-Null }
$output = Join-Path $outputDir $(if ($Test) { 'UartMotorHostTest.exe' } else { 'UartMotorHost.exe' })
$source = @('Program.cs', 'Protocol.cs', 'MotorLink.cs', 'MainForm.cs', 'SelfTest.cs') |
    ForEach-Object { Join-Path $PSScriptRoot $_ }
$target = if ($Test) { 'exe' } else { 'winexe' }
& $compiler /nologo /codepage:65001 /optimize+ /warn:4 /warnaserror+ "/target:$target" "/out:$output" `
    /reference:System.dll /reference:System.Core.dll `
    /reference:System.Drawing.dll /reference:System.Windows.Forms.dll $source
if ($LASTEXITCODE -ne 0) { throw "C# compilation failed with exit code $LASTEXITCODE" }
if ($Package) { Write-Output $output; exit 0 }
if ($BuildOnly) { Write-Output $output; exit 0 }
if ($Test) { & $output --self-test; exit $LASTEXITCODE }
& $output
