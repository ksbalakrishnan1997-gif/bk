# Gets WebView2Loader.dll (64-bit) from Microsoft's official NuGet package "Microsoft.Web.WebView2" into this folder.
# BKPlayer.exe loads it at run time to show the YouTube website inside the player.  Prints WEBVIEW2_OK / WEBVIEW2_FAILED.
param([string]$Dest = $PSScriptRoot)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$target = Join-Path $Dest 'WebView2Loader.dll'
$ok = Test-Path $target
if (-not $ok) {                      # already somewhere in this folder (for example in a subfolder)? then just use it, no download
    $have = Get-ChildItem $Dest -Recurse -Filter 'WebView2Loader.dll' -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($have) { Copy-Item $have.FullName $target -Force; $ok = Test-Path $target; Write-Host 'Found WebView2Loader.dll, no download needed.' }
}
for ($try = 1; $try -le 3 -and -not $ok; $try++) {
    try {
        Write-Host "Downloading WebView2Loader.dll (try $try of 3, about 10 MB package) ..."
        $work = Join-Path $env:TEMP 'bk_webview2'
        Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
        New-Item -ItemType Directory -Path $work | Out-Null
        $zip = Join-Path $work 'webview2.zip'
        Invoke-WebRequest 'https://www.nuget.org/api/v2/package/Microsoft.Web.WebView2' -OutFile $zip -UseBasicParsing
        $ex = Join-Path $work 'x'
        Expand-Archive -Path $zip -DestinationPath $ex -Force
        $dll = Get-ChildItem $ex -Recurse -Filter 'WebView2Loader.dll' | Where-Object { $_.FullName -match 'win-x64|\\x64\\' } | Select-Object -First 1
        if (-not $dll) { throw 'WebView2Loader.dll (64-bit) was not found in the package.' }
        Copy-Item $dll.FullName $target -Force
        Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
        $ok = Test-Path $target
    } catch {
        Write-Host "Problem: $($_.Exception.Message)"
        Start-Sleep -Seconds 3
    }
}
if ($ok) { Write-Host 'WEBVIEW2_OK' } else { Write-Host 'WEBVIEW2_FAILED' }

# Microsoft's small WebView2 Runtime setup (Evergreen bootstrapper, about 2 MB).  The installer runs it when a PC does not have the runtime yet.
$boot = Join-Path $Dest 'MicrosoftEdgeWebview2Setup.exe'
if (-not (Test-Path $boot)) {
    $have = Get-ChildItem $Dest -Recurse -Filter 'MicrosoftEdgeWebview2Setup.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($have) { Copy-Item $have.FullName $boot -Force; Write-Host 'Found the WebView2 Runtime setup, no download needed.' }
}
for ($try = 1; $try -le 3 -and -not (Test-Path $boot); $try++) {
    try {
        Write-Host "Downloading the WebView2 Runtime setup (try $try of 3) ..."
        Invoke-WebRequest 'https://go.microsoft.com/fwlink/p/?LinkId=2124703' -OutFile $boot -UseBasicParsing
        if ((Get-Item $boot).Length -lt 500KB) { Remove-Item $boot -Force; throw 'The download was too small.' }
    } catch {
        Write-Host "Problem: $($_.Exception.Message)"
        Start-Sleep -Seconds 3
    }
}
if (Test-Path $boot) { Write-Host 'WEBVIEW2_SETUP_OK' } else { Write-Host 'WEBVIEW2_SETUP_MISSING' }
