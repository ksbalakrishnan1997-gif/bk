# Gets the VLC playback engine (libVLC + its plugins) into the "vlc" folder next to this script.
# BKPlayer.exe loads it at run time, so it plays MKV, HEVC, AV1, FLV, TS, VOB and every other format VLC plays.
# MAKE_APP.ps1 starts this in the background while the compiler is prepared.  Prints VLC_OK / VLC_FAILED.
# Order: a "vlc" folder that is already here -> the vlc folder of the installed BK Multimedia Player -> a 64-bit VLC installed on this PC -> download the portable VLC zip (about 40 MB).
param([string]$Dest = (Join-Path $PSScriptRoot 'vlc'), [switch]$Force)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

function Test-Vlc64($dir) {
    $f = Join-Path $dir 'libvlc.dll'
    if (-not ((Test-Path $f) -and (Test-Path (Join-Path $dir 'libvlccore.dll')) -and (Test-Path (Join-Path $dir 'plugins')))) { return $false }
    try {
        $b = [IO.File]::ReadAllBytes($f)[0..1023]
        $pe = [BitConverter]::ToInt32($b, 0x3C)
        return ([BitConverter]::ToUInt16($b, $pe + 4) -eq 0x8664)
    } catch { return $false }
}

function Trim-Vlc($dir) {      # remove what a player that only uses libVLC never needs
    foreach ($n in 'locale', 'skins', 'Documentation', 'plugins\gui', 'plugins\plugins.dat', 'vlc.exe', 'uninstall.exe', 'vlc-cache-gen.exe') {
        Remove-Item (Join-Path $dir $n) -Recurse -Force -ErrorAction SilentlyContinue
    }
}

$ok = $false
if (-not $Force) {
    if (Test-Vlc64 $Dest) {
        Write-Host 'The vlc folder is already here. Not downloading it again.'
        $ok = $true
    } else {
        foreach ($bk in @((Join-Path $env:ProgramFiles 'BK Multimedia Player\vlc'), (Join-Path $env:LOCALAPPDATA 'Programs\BK Multimedia Player\vlc'))) {
            if (-not $ok -and (Test-Vlc64 $bk)) {      # the installed player already has the engine: copy it from this PC, no download
                Write-Host "The installed player already has the VLC engine ($bk). Copying it, not downloading."
                New-Item -ItemType Directory -Force $Dest | Out-Null
                Copy-Item (Join-Path $bk '*') $Dest -Recurse -Force
                $ok = Test-Vlc64 $Dest
            }
        }
        foreach ($pf in @($env:ProgramFiles, $env:LOCALAPPDATA)) {
            $inst = Join-Path $pf 'VideoLAN\VLC'
            if (-not $ok -and $pf -and (Test-Vlc64 $inst)) {
                Write-Host "VLC is already installed ($inst). Copying its engine, not downloading."
                New-Item -ItemType Directory -Force $Dest | Out-Null
                Copy-Item (Join-Path $inst 'libvlc.dll'), (Join-Path $inst 'libvlccore.dll') $Dest -Force
                Copy-Item (Join-Path $inst 'plugins') $Dest -Recurse -Force
                if (Test-Path (Join-Path $inst 'lua')) { Copy-Item (Join-Path $inst 'lua') $Dest -Recurse -Force }
                Trim-Vlc $Dest
                $ok = Test-Vlc64 $Dest
            }
        }
    }
}

for ($try = 1; $try -le 3 -and -not $ok; $try++) {
    try {
        Write-Host "Downloading the VLC engine (try $try of 3, about 40 MB) ..."
        $base = 'https://get.videolan.org/vlc'
        $ver = '3.0.24'                                   # used when the newest version cannot be read from the site
        try {
            $page = (Invoke-WebRequest "$base/last/win64/" -UseBasicParsing).Content
            if ($page -is [byte[]]) { $page = [Text.Encoding]::UTF8.GetString($page) }
            $v = [regex]::Matches($page, 'vlc-(\d+\.\d+\.\d+)-win64\.zip') | ForEach-Object { [version]$_.Groups[1].Value } | Sort-Object -Descending | Select-Object -First 1
            if ($v) { $ver = $v.ToString() }
        } catch { Write-Host "Could not read the newest version, using $ver." }
        $name = "vlc-$ver-win64.zip"
        $url = "$base/$ver/win64/$name"
        $work = Join-Path $env:TEMP 'bk_vlc'
        Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
        New-Item -ItemType Directory -Path $work | Out-Null
        $zip = Join-Path $work $name
        Invoke-WebRequest $url -OutFile $zip -UseBasicParsing
        if ((Get-Item $zip).Length -lt 20MB) { throw 'The download is not a complete VLC package.' }
        try {                                             # check it against the checksum VideoLAN publishes
            $c = (Invoke-WebRequest "$url.sha256" -UseBasicParsing).Content
            if ($c -is [byte[]]) { $c = [Text.Encoding]::UTF8.GetString($c) }
            $m = [regex]::Match($c, '[0-9a-fA-F]{64}')
            if ($m.Success) {
                if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $m.Value) { throw 'The checksum does not match. The download is damaged.' }
                Write-Host 'Checksum is correct.'
            }
        } catch { if ($_.Exception.Message -like '*checksum does not match*') { throw } }
        $ex = Join-Path $work 'x'
        Expand-Archive -Path $zip -DestinationPath $ex -Force
        $lib = Get-ChildItem $ex -Recurse -Filter libvlc.dll | Select-Object -First 1
        if (-not $lib) { throw 'libvlc.dll was not found in the package.' }
        Remove-Item $Dest -Recurse -Force -ErrorAction SilentlyContinue
        New-Item -ItemType Directory -Force $Dest | Out-Null
        Copy-Item (Join-Path $lib.DirectoryName '*') $Dest -Recurse -Force
        Trim-Vlc $Dest
        Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
        $ok = Test-Vlc64 $Dest
        if (-not $ok) { throw 'The VLC engine is incomplete.' }
    } catch {
        Write-Host "Problem: $($_.Exception.Message)"
        Start-Sleep -Seconds 3
    }
}
if ($ok) { Write-Host 'VLC_OK' } else { Write-Host 'VLC_FAILED' }
