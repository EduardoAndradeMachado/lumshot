# Compila, instala em %LOCALAPPDATA%\Programs\Lumshot e reabre na bandeja (tecla Print).
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$qt = 'C:\Qt\6.9.3\msvc2022_64'
$vcvars = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
$prefix = "$env:LOCALAPPDATA\Programs\Lumshot"
$exe = "$prefix\bin\lumshot.exe"
# Builds anteriores ao nome Lumshot instalavam aqui
$oldPrefix = "$env:LOCALAPPDATA\Programs\Flameshot"
$oldExe = "$oldPrefix\bin\flameshot.exe"
$runKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'

$configure = ''
if (-not (Test-Path "$root\build\build.ninja")) {
    $configure = "cmake -S `"$root`" -B `"$root\build`" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$qt -DDISABLE_UPDATE_CHECKER=ON -DENABLE_IMGUR=OFF && "
}
cmd.exe /c "call `"$vcvars`" >nul && $configure cmake --build `"$root\build`""
if ($LASTEXITCODE -ne 0) { throw "build falhou" }

# Só as cópias deste projeto: um Flameshot instalado em outro lugar continua aberto
$ours = @($prefix, $oldPrefix, "$root\build")
Get-Process lumshot, flameshot -ErrorAction SilentlyContinue |
    Where-Object { $p = $_.Path; $p -and ($ours | Where-Object { $p.StartsWith($_, 'OrdinalIgnoreCase') }) } |
    Stop-Process -Force
Start-Sleep -Milliseconds 500
cmake --install "$root\build" --prefix $prefix | Out-Null
if ($LASTEXITCODE -ne 0) { throw "install falhou" }

if (Test-Path $oldExe) {
    # Leva a configuração e a posição da janela para a instalação nova
    $copies = @{ 'flameshot.ini' = 'lumshot.ini'; 'lumshot-janela.ini' = 'lumshot-janela.ini' }
    foreach ($from in $copies.Keys) {
        $source = "$oldPrefix\bin\$from"; $target = "$prefix\bin\$($copies[$from])"
        if ((Test-Path $source) -and -not (Test-Path $target)) { Copy-Item $source $target }
    }
    $oldRun = (Get-ItemProperty $runKey -Name 'Flameshot' -ErrorAction SilentlyContinue).Flameshot
    if ($oldRun -eq $oldExe) { Remove-ItemProperty $runKey -Name 'Flameshot' }
    $oldAppPath = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\App Paths\flameshot.exe'
    if ((Get-ItemProperty $oldAppPath -Name 'Path' -ErrorAction SilentlyContinue).Path -eq "$oldPrefix\bin") {
        Remove-Item $oldAppPath -Recurse
    }
    Remove-Item $oldPrefix -Recurse -Force
    "migrado de $oldPrefix"
}

Set-ItemProperty $runKey -Name 'Lumshot' -Value $exe

# Atalho no Menu Iniciar, para achar o Lumshot pela busca do Windows
$shortcut = (New-Object -ComObject WScript.Shell).CreateShortcut(
    "$env:APPDATA\Microsoft\Windows\Start Menu\Programs\Lumshot.lnk")
$shortcut.TargetPath = $exe
$shortcut.WorkingDirectory = Split-Path $exe
$shortcut.IconLocation = "$exe,0"
$shortcut.Description = 'Captura de tela rápida, leve e bonita'
$shortcut.Save()

Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe)

# O Windows guarda por caminho do exe se o ícone fica visível na barra; um
# exe novo começa oculto. Herda a escolha feita para a instalação antiga.
$icons = 'HKCU:\Control Panel\NotifyIconSettings'
$entries = Get-ChildItem $icons -ErrorAction SilentlyContinue | ForEach-Object { Get-ItemProperty $_.PSPath }
if ($entries | Where-Object { $_.ExecutablePath -eq $oldExe -and $_.IsPromoted -eq 1 }) {
    for ($i = 0; $i -lt 10; $i++) {
        $mine = Get-ChildItem $icons | Where-Object { (Get-ItemProperty $_.PSPath).ExecutablePath -eq $exe }
        if ($mine) { Set-ItemProperty $mine.PSPath -Name IsPromoted -Value 1 -Type DWord; break }
        Start-Sleep -Milliseconds 500
    }
}
"instalado: $exe"
