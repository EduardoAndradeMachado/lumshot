# Compila, instala em %LOCALAPPDATA%\Programs\Flameshot e reabre na bandeja (tecla Print).
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$qt = 'C:\Qt\6.9.3\msvc2022_64'
$vcvars = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
$prefix = "$env:LOCALAPPDATA\Programs\Flameshot"
$exe = "$prefix\bin\flameshot.exe"

$configure = ''
if (-not (Test-Path "$root\build\build.ninja")) {
    $configure = "cmake -S `"$root`" -B `"$root\build`" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$qt -DDISABLE_UPDATE_CHECKER=ON -DENABLE_IMGUR=OFF && "
}
cmd.exe /c "call `"$vcvars`" >nul && $configure cmake --build `"$root\build`""
if ($LASTEXITCODE -ne 0) { throw "build falhou" }

Get-Process flameshot -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 500
cmake --install "$root\build" --prefix $prefix | Out-Null
if ($LASTEXITCODE -ne 0) { throw "install falhou" }

Set-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run' -Name 'Flameshot' -Value $exe
Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe)
"instalado: $exe"
