$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
function Invoke-BuildStep {
    & $args[0] $args[1..($args.Length-1)]
    if ($LASTEXITCODE) { throw "Failed: $args" }
}
Invoke-BuildStep npm.cmd run check
Invoke-BuildStep npm.cmd run build
Invoke-BuildStep npm.cmd test
Invoke-BuildStep cmake -S . -B build -G "Visual Studio 17 2022" -A x64
Invoke-BuildStep cmake --build build --config Release
$version = (Get-Content package.json -Raw | ConvertFrom-Json).version
$folder = "build/stage-$version/Merkdown"
New-Item -ItemType Directory "$folder/web",releases -Force | Out-Null
Copy-Item build/Release/Merkdown.dll,LICENSE,README.md,dist/THIRD_PARTY_NOTICES.txt $folder
Copy-Item vendor/LICENSE.txt "$folder/WebView2-LICENSE.txt"
Copy-Item dist/index.html,dist/host.js,dist/webview.js,dist/webview.css "$folder/web"
# Keep the demonstrations linked from the installed README available offline.
New-Item -ItemType Directory "$folder/assets/details","$folder/samples" -Force | Out-Null
Copy-Item assets/details/*.gif "$folder/assets/details"
Copy-Item samples/preview-options.md,samples/flowchart-showcase.md "$folder/samples"
Compress-Archive -Path $folder,INSTALL.txt -DestinationPath "releases/Merkdown-$version-x64.zip" -Force

