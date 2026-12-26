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
Set-Content "$dir\unsupported.txt" "Unsupported tab sentinel"
Add-Content "$dir\smoke.md" "
| Stage | Notes | Owner |
| --- | --- | --- |
| First | Before<br>

<br/>After | Team |
| Last | Done |

|

[Raw diagram](raw.mmd)"
Set-Content "$dir\raw.mmd" "flowchart LR
  Source --> Destination"
$old = $env:WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS
try {
    $env:WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS="--remote-debugging-port=0"
    $proc = Start-Process "$dir\notepad++.exe" -ArgumentList '-multiInst -nosession -notabbar unsupported.txt smoke.md' -WorkingDirectory $dir -PassThru -WindowStyle Hidden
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
    if (!('Merkdown.PreviewSmoke' -as [type])) {
        Add-Type -Name PreviewSmoke -Namespace Merkdown -MemberDefinition @'
        [System.Runtime.InteropServices.DllImport("user32.dll")]
        public static extern IntPtr SendMessage(IntPtr hwnd, uint msg, IntPtr view, IntPtr index);
        private delegate bool Visit(IntPtr hwnd, IntPtr data);
        [System.Runtime.InteropServices.DllImport("user32.dll")]
        private static extern bool EnumChildWindows(IntPtr parent, Visit visit, IntPtr data);
        [System.Runtime.InteropServices.DllImport("user32.dll")]
        private static extern IntPtr GetDlgItem(IntPtr parent, int id);
        [System.Runtime.InteropServices.DllImport("user32.dll", CharSet=System.Runtime.InteropServices.CharSet.Unicode)]
        private static extern int GetWindowText(IntPtr hwnd, System.Text.StringBuilder title, int size);
        [System.Runtime.InteropServices.DllImport("user32.dll")]
        public static extern bool IsWindowVisible(IntPtr hwnd);
        public static IntPtr Panel(IntPtr host) {
            IntPtr panel = IntPtr.Zero;
            EnumChildWindows(host, (hwnd, data) => {
                var label = GetDlgItem(hwnd, 100);
                if (label == IntPtr.Zero) return true;
                var title = new System.Text.StringBuilder(64);
                GetWindowText(label, title, 64);
                if (title.ToString() != "Loading preview...") return true;
                panel = hwnd;
                return false;
            }, IntPtr.Zero);
            return panel;
        }
'@
    }
    # NPPM_ACTIVATEDOC in the isolated instance. The text file is tab zero.
    $panel = [Merkdown.PreviewSmoke]::Panel($proc.MainWindowHandle)
    if (!$panel -or ![Merkdown.PreviewSmoke]::IsWindowVisible($panel)) {throw 'Missing native preview panel'}
    $main = $proc.MainWindowHandle
    foreach ($mode in 'detach','attach') {
        node scripts/inspect.cjs (Get-Content $port.FullName -First 1) $mode
        if ($LASTEXITCODE) {throw "Could not $mode preview"}
        Write-Host "$mode preview passed"
        foreach ($index in 0,1) {
            [void][Merkdown.PreviewSmoke]::SendMessage($main, 2052, 0, $index)
            $proc.Refresh()
            $name = @('unsupported.txt','smoke.md')[$index]
            if (!$proc.MainWindowTitle.Contains($name)) {throw "Could not activate $name"}
            if ([Merkdown.PreviewSmoke]::IsWindowVisible($panel) -ne [bool]$index) {throw "Unexpected native panel visibility on $name"}
            node scripts/inspect.cjs (Get-Content $port.FullName -First 1) $name
            if ($LASTEXITCODE) {throw "Preview visibility failed for $name"}
        }
    }
} finally {
    $env:WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS=$old
    if ($proc -and !$proc.HasExited) {
        $proc.CloseMainWindow() | Out-Null
        if (!$proc.WaitForExit(5000) -or $proc.ExitCode) {throw "Shutdown failed $($proc.ExitCode)"}
    }
}
