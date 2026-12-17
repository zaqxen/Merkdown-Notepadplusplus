param([string]$Portable='build/portable')
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
if (!(Test-Path "$Portable/doLocalConf.xml")) {throw 'Use an unpacked, clean portable x64 distribution.'}
$version = (Get-Content package.json -Raw | ConvertFrom-Json).version
$dir = Join-Path $PWD ("build\smoke-" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory "$dir\plugins\Config" | Out-Null
Copy-Item "$Portable/*" $dir -Recurse -Force
Set-Content "$dir\plugins\Config\Merkdown.ini" "[Preview]
Automatic=1"
Expand-Archive "releases/Merkdown-$version-x64.zip" "$dir\extracted"
Copy-Item "$dir\extracted\Merkdown" "$dir\plugins" -Recurse
Copy-Item README.md "$dir\smoke.md"
Add-Content "$dir\smoke.md" "
[Raw diagram](raw.mmd)"
Set-Content "$dir\raw.mmd" "flowchart LR
  Source --> Destination"
$old = $env:WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS
try {
    $env:WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS="--remote-debugging-port=0"
    $proc = Start-Process "$dir\notepad++.exe" -ArgumentList '-nosession -notabbar smoke.md' -WorkingDirectory $dir -PassThru -WindowStyle Hidden
    for ($i=0; $i -lt 20; $i++) {
        Start-Sleep -Milliseconds 500
        if ($proc.HasExited) {throw "Notepad++ exited $($proc.ExitCode)"}
        $port = Get-ChildItem "$dir/plugins/Config" -Filter DevToolsActivePort -Recurse | Select-Object -First 1
        if ($port) {break}
    }
    if (!$port) {throw 'WebView2 did not start'}
    Start-Sleep -Seconds 2
    node scripts/inspect.cjs (Get-Content $port.FullName -First 1)
    if ($LASTEXITCODE) {throw 'WebView2 render check failed'}
    $proc.Refresh()
    if ($proc.MainWindowTitle -notmatch 'raw\.mmd') {throw 'Relative file did not open in Notepad++'}
} finally {
    $env:WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS=$old
    if ($proc -and !$proc.HasExited) {
        $proc.CloseMainWindow() | Out-Null
        if (!$proc.WaitForExit(5000) -or $proc.ExitCode) {throw "Shutdown failed $($proc.ExitCode)"}
    }
}
