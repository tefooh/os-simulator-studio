$ErrorActionPreference = 'Stop'
$desktop = $PSScriptRoot
$dashboard = Join-Path (Split-Path -Parent $desktop) 'dashboard'
$node = (Get-Command node.exe).Source
$npm = (Get-Command npm.cmd).Source

if (-not $env:OS_SIM_EXE -and -not (Test-Path (Join-Path $dashboard 'build/os_sim.exe'))) {
    & (Join-Path $dashboard 'Build-Simulator.ps1')
}
if (-not (Test-Path (Join-Path $desktop 'node_modules/vite/bin/vite.js'))) {
    & $npm --prefix $desktop ci
    if ($LASTEXITCODE -ne 0) { throw 'Dependency installation failed.' }
}
if (-not (Test-Path (Join-Path $desktop 'dist/index.html'))) {
    & $npm --prefix $desktop run build
    if ($LASTEXITCODE -ne 0) { throw 'Desktop build failed.' }
}

function Test-LocalEndpoint([string]$Url) {
    try {
        $response = Invoke-WebRequest -UseBasicParsing -Uri $Url -TimeoutSec 2
        return $response.StatusCode -eq 200
    } catch {
        return $false
    }
}

if (-not (Test-LocalEndpoint 'http://127.0.0.1:4319/')) {
    $dashboardProcess = Start-Process -FilePath $node -ArgumentList 'server.mjs' -WorkingDirectory $dashboard -WindowStyle Hidden -PassThru
}
if (-not (Test-LocalEndpoint 'http://127.0.0.1:4320/')) {
    $desktopProcess = Start-Process -FilePath $node -ArgumentList 'node_modules/vite/bin/vite.js','preview' -WorkingDirectory $desktop -WindowStyle Hidden -PassThru
}
for ($attempt = 0; $attempt -lt 30; $attempt++) {
    if (($dashboardProcess -and $dashboardProcess.HasExited) -or ($desktopProcess -and $desktopProcess.HasExited)) { break }
    if ((Test-LocalEndpoint 'http://127.0.0.1:4319/') -and (Test-LocalEndpoint 'http://127.0.0.1:4320/')) {
        Start-Process 'http://127.0.0.1:4320/'
        exit 0
    }
    Start-Sleep -Seconds 1
}
throw 'Startup failed. Check ports 4319 and 4320, then start the services manually to see their logs.'
