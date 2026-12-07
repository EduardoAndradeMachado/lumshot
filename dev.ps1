# Recompila só o que mudou e abre a tela de captura já com uma área selecionada.
#   .\dev.ps1                      -> compila e abre
#   .\dev.ps1 -NoBuild             -> só abre
#   .\dev.ps1 -Region 600x300+400+300
param(
    [switch]$NoBuild,
    [string]$Region = '243x130+760+430'
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$qt = 'C:\Qt\6.9.3\msvc2022_64'
$vcvars = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'

# O Flameshot só aceita uma instância: com a instalada aberta, o "gui" da cópia
# de dev seria entregue a ela. Para voltar a usar a instalada: .\install.ps1
Get-Process flameshot -ErrorAction SilentlyContinue | Stop-Process -Force

if (-not $NoBuild) {
    $configure = ''
    if (-not (Test-Path "$root\build\build.ninja")) {
        $configure = "cmake -S `"$root`" -B `"$root\build`" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$qt -DDISABLE_UPDATE_CHECKER=ON -DENABLE_IMGUR=OFF && "
    }
    cmd.exe /c "call `"$vcvars`" >nul && $configure cmake --build `"$root\build`""
    if ($LASTEXITCODE -ne 0) { throw "build falhou" }
}

$env:PATH = "$qt\bin;" + $env:PATH
Start-Process -FilePath "$root\build\src\flameshot.exe" -ArgumentList @('gui', '--region', $Region)
