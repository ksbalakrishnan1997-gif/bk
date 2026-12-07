# -Update : only rebuild BKPlayer.exe and put it into the program that is already installed. The tutorial page BKPlayer_tutorial.html is copied too.
#           Nothing big is downloaded or copied again (VLC and the compiler stay as they are).
param([switch]$Update)
$ErrorActionPreference = 'Stop'
try {
    $here = Split-Path -Parent $MyInvocation.MyCommand.Path
    Set-Location $here
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $tools = Join-Path $env:LOCALAPPDATA 'BKTools'
    # where the program is already installed (its vlc folder and WebView2Loader.dll are reused, never downloaded again)
    $installDirs = @((Join-Path $env:ProgramFiles 'BK Multimedia Player'), (Join-Path $env:LOCALAPPDATA 'Programs\BK Multimedia Player'))
    New-Item -ItemType Directory -Force $tools | Out-Null

    # ---- VLC engine (libVLC + plugins): downloaded in the background too; BKPlayer.exe loads it from the vlc folder
    $vlcScript = Join-Path $here 'get_vlc.ps1'
    $vlcOut = Join-Path $env:TEMP 'bk_vlc_out.txt'
    $vlcErr = Join-Path $env:TEMP 'bk_vlc_err.txt'
    Remove-Item $vlcOut, $vlcErr -Force -ErrorAction SilentlyContinue
    $vlcHave = (Test-Path (Join-Path $here 'vlc\libvlc.dll')) -and (Test-Path (Join-Path $here 'vlc\libvlccore.dll')) -and (Test-Path (Join-Path $here 'vlc\plugins'))
    $vl = $null
    if ($Update) {
        Write-Host 'Update only: the VLC engine is not needed, nothing is downloaded.'
        $vlcHave = $true
    } elseif ($vlcHave) {
        Write-Host 'The vlc folder is already here. Not downloading it again.'
    } else {
        $vl = Start-Process -FilePath 'powershell.exe' -WindowStyle Hidden -PassThru `
            -RedirectStandardOutput $vlcOut -RedirectStandardError $vlcErr `
            -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$vlcScript`""
        $null = $vl.Handle
        Write-Host 'The VLC video engine is downloading in the background ...'
    }

    # ---- Step 1: compiler
    $gcc = Get-ChildItem $tools -Recurse -Filter gcc.exe -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $gcc) {
        Write-Host 'Step 1 of 3: downloading the C compiler (about 80 MB)...'
        $rel = Invoke-RestMethod 'https://api.github.com/repos/skeeto/w64devkit/releases/latest' -Headers @{ 'User-Agent' = 'bk' }
        $asset = $rel.assets | Where-Object { $_.name -match '^w64devkit-x64-.*\.exe$' -and $_.name -notmatch 'fortran|i686' } | Select-Object -First 1
        if (-not $asset) { throw 'Could not find the compiler download.' }
        $f = Join-Path $env:TEMP $asset.name
        Invoke-WebRequest $asset.browser_download_url -OutFile $f -UseBasicParsing
        Start-Process -FilePath $f -ArgumentList "-o`"$tools`"", '-y' -Wait
        $gcc = Get-ChildItem $tools -Recurse -Filter gcc.exe -ErrorAction SilentlyContinue | Select-Object -First 1
        if (-not $gcc) { throw 'Compiler did not install.' }
    }
    $env:PATH = "$($gcc.DirectoryName);$env:PATH"

    # ---- Step 2: build the exe
    Write-Host 'Step 2 of 3: building BKPlayer.exe ...'
    & windres bkplayer.rc -O coff -o bkplayer_res.o
    if ($LASTEXITCODE -ne 0) { throw 'windres failed' }
    & gcc -O2 -mwindows -static -o BKPlayer.exe bkplayer.c bkplayer_res.o -lmfplay -lmfplat -lmfreadwrite -lmfuuid -lwinmm -lcomctl32 -lcomdlg32 -lshell32 -lole32 -loleaut32 -lwinhttp -lcrypt32 -luser32 -lgdi32
    if ($LASTEXITCODE -ne 0) { throw 'Compile failed - copy the messages above and send them to Claude.' }
    Write-Host 'BKPlayer.exe is ready.'

    # ---- NVDA controller client: lets BKPlayer speak the subtitles straight through NVDA
    if (-not (Test-Path (Join-Path $here 'nvdaControllerClient64.dll'))) {
        try {
            Write-Host 'Getting the small NVDA helper file (nvdaControllerClient64.dll) ...'
            $zip = Join-Path $env:TEMP 'nvda_cc.zip'
            $got = $false
            foreach ($u in @('https://download.nvaccess.org/releases/2024.4/nvda_2024.4_controllerClient.zip', 'https://www.nvaccess.org/files/nvda/releases/2024.4/nvda_2024.4_controllerClient.zip')) {
                try { Invoke-WebRequest $u -OutFile $zip -UseBasicParsing; $got = $true; break } catch { }
            }
            if ($got) {
                $ex = Join-Path $env:TEMP 'nvda_cc'
                if (Test-Path $ex) { Remove-Item $ex -Recurse -Force }
                Expand-Archive $zip -DestinationPath $ex -Force
                $dll = Get-ChildItem $ex -Recurse -Filter 'nvdaControllerClient*.dll' | Where-Object { $_.FullName -match 'x64' } | Select-Object -First 1
                if ($dll) { Copy-Item $dll.FullName (Join-Path $here 'nvdaControllerClient64.dll') -Force }
            }
        } catch { }
        if (-not (Test-Path (Join-Path $here 'nvdaControllerClient64.dll'))) {
            Write-Host 'Could not get the NVDA helper file. BKPlayer will still talk to NVDA with its built-in method.'
        }
    }

    # ---- WebView2Loader.dll: shows the YouTube website inside the player (an installed copy is reused, no download)
    $wvHere = Join-Path $here 'WebView2Loader.dll'
    if (-not (Test-Path $wvHere)) {
        foreach ($t in $installDirs) {
            if (-not (Test-Path $wvHere) -and (Test-Path (Join-Path $t 'WebView2Loader.dll'))) {
                Copy-Item (Join-Path $t 'WebView2Loader.dll') $wvHere -Force
                Write-Host "WebView2Loader.dll taken from the installed program ($t). Not downloading it."
            }
        }
    }
    if (-not (Test-Path $wvHere) -or -not (Test-Path (Join-Path $here 'MicrosoftEdgeWebview2Setup.exe'))) {
        try { & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $here 'get_webview2.ps1') | Out-Host } catch { }
        if (-not (Test-Path $wvHere)) {
            Write-Host 'Could not get WebView2Loader.dll. The YouTube window will not open until it is beside BKPlayer.exe.'
        }
    }

    # ---- the VLC engine must be finished before the installer is made
    if ($vl -and -not $vl.HasExited) {
        Write-Host 'Waiting for the VLC engine download to finish ...'
        $vl.WaitForExit()
    }
    $vlcLog = if (-not $vl) { 'VLC_OK' } elseif (Test-Path $vlcOut) { Get-Content $vlcOut -Raw } else { '' }
    if ($Update) {
        # nothing to check: the installed vlc folder stays as it is
    } elseif (($vlcLog -match 'VLC_OK') -and (Test-Path (Join-Path $here 'vlc\libvlc.dll'))) {
        Write-Host 'The VLC engine is ready (folder vlc). It goes into the installer.'
    } else {
        Write-Host 'WARNING: the VLC engine could not be downloaded. Videos will use the Windows engine only. Run MAKE_APP.bat again with internet.' -ForegroundColor Yellow
    }

    # ---- update only: put the new BKPlayer.exe into the installed program and stop here
    if ($Update) {
        $done = $false
        $copyFailed = $false
        foreach ($t in $installDirs) {
            if (Test-Path (Join-Path $t 'BKPlayer.exe')) {
                try {
                    Copy-Item (Join-Path $here 'BKPlayer.exe') (Join-Path $t 'BKPlayer.exe') -Force
                    if (Test-Path (Join-Path $here 'BKPlayer_tutorial.html')) { Copy-Item (Join-Path $here 'BKPlayer_tutorial.html') (Join-Path $t 'BKPlayer_tutorial.html') -Force }
                    if ((Test-Path $wvHere) -and -not (Test-Path (Join-Path $t 'WebView2Loader.dll'))) { Copy-Item $wvHere (Join-Path $t 'WebView2Loader.dll') -Force }
                    if ((Test-Path (Join-Path $here 'MicrosoftEdgeWebview2Setup.exe')) -and -not (Test-Path (Join-Path $t 'MicrosoftEdgeWebview2Setup.exe'))) { Copy-Item (Join-Path $here 'MicrosoftEdgeWebview2Setup.exe') (Join-Path $t 'MicrosoftEdgeWebview2Setup.exe') -Force }
                    Write-Host "UPDATED: BKPlayer.exe and BKPlayer_tutorial.html in $t (VLC and your settings were not touched). The big tutorial opens once the next time the player starts."
                    $done = $true
                } catch {
                    Write-Host "FAILED to replace BKPlayer.exe in $t : $($_.Exception.Message)" -ForegroundColor Yellow
                    Write-Host "This usually means BK Multimedia Player was still open. Close it fully (check it is not still running in Task Manager) and run this update again." -ForegroundColor Yellow
                    $copyFailed = $true
                }
            }
        }
        if (-not $done) { Write-Host 'No installed copy was updated. The new BKPlayer.exe is in this folder; run MAKE_APP.bat once to make the installer.'; $copyFailed = $true }
        if ($copyFailed) { throw 'The new BKPlayer.exe was built but could not be put in place. See the message above.' }
        return
    }

    # ---- Step 3: installer
    Write-Host 'Step 3 of 3: making the installer ...'
    $isDir = Join-Path $tools 'InnoSetup'
    $iscc = Get-ChildItem $isDir -Recurse -Filter ISCC.exe -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName
    if (-not $iscc) {
        Write-Host 'Downloading Inno Setup ...'
        $is = Join-Path $env:TEMP 'innosetup.exe'
        $ok = $false
        try {
            $rels = Invoke-RestMethod 'https://api.github.com/repos/jrsoftware/issrc/releases' -Headers @{ 'User-Agent' = 'bk' }
            foreach ($r in $rels) {
                $a = $r.assets | Where-Object { $_.name -match '^innosetup-\d+\.\d+\.\d+\.exe$' } | Select-Object -First 1
                if ($a) { Invoke-WebRequest $a.browser_download_url -OutFile $is -UseBasicParsing; $ok = $true; break }
            }
        } catch { Write-Host 'GitHub download failed, trying the official site ...' }
        if (-not $ok) {
            Invoke-WebRequest 'https://files.jrsoftware.org/is/6/innosetup-6.7.4.exe' -OutFile $is -UseBasicParsing
            $ok = $true
        }
        Start-Process -FilePath $is -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/CURRENTUSER', "/DIR=`"$isDir`"" -Wait
        $iscc = Get-ChildItem $isDir -Recurse -Filter ISCC.exe -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName
    }
    if ($iscc) {
        & $iscc 'BKPlayer_setup.iss'
        Write-Host ''
        Write-Host 'DONE. Your installer is in the Output folder: BKPlayer_Setup.exe'
        Start-Process explorer.exe (Join-Path $here 'Output')
    } else {
        Write-Host 'Installer maker could not be installed, but BKPlayer.exe works by itself.'
        Start-Process explorer.exe $here
    }
}
catch {
    Write-Host ''
    Write-Host "PROBLEM: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
