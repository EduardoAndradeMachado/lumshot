# Gera os banners do README (claro e escuro, em 2x) a partir de banner.html
$edge = 'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe'
$out = Resolve-Path (Join-Path $PSScriptRoot '..\..\.github\readme')
$page = (Resolve-Path (Join-Path $PSScriptRoot 'banner.html')).Path.Replace([char]92, [char]47)
$profile = Join-Path $env:TEMP 'lumshot-banner-edge'
foreach ($theme in 'escuro', 'claro') {
    $query = if ($theme -eq 'claro') { '?light' } else { '' }
    & $edge --headless=new --disable-gpu --hide-scrollbars --force-device-scale-factor=2 `
        --window-size=1280,400 --user-data-dir=$profile `
        "--screenshot=$out\banner-$theme.png" "file:///$page$query" 2>$null | Out-Null
}
Get-ChildItem $out -Filter 'banner-*.png' | ForEach-Object { "$($_.Name) $($_.Length)" }
