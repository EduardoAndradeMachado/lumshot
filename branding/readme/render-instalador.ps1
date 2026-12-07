# Gera as imagens do instalador WiX a partir de instalador.html
$edge = 'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe'
$out = Resolve-Path (Join-Path $PSScriptRoot '..\..\packaging\win-installer\Bitmaps')
$page = (Resolve-Path (Join-Path $PSScriptRoot 'instalador.html')).Path.Replace([char]92, [char]47)
$profileBase = Join-Path $env:TEMP "lumshot-wix-edge"
$sizes = @{ dialog = '493,312'; banner = '493,58' }
foreach ($kind in $sizes.Keys) {
    $png = Join-Path $env:TEMP "lumshot-wix-$kind.png"
    Remove-Item $png -ErrorAction SilentlyContinue
    # Edge sometimes exits before writing the file when started right after another run
    for ($try = 0; $try -lt 3 -and -not (Test-Path $png); $try++) {
        Start-Sleep -Seconds $try
        Start-Process $edge -Wait -ArgumentList '--headless=new', '--disable-gpu', '--hide-scrollbars',
            '--force-device-scale-factor=1', '--window-size=493,400', "--user-data-dir=$profileBase-$kind",
            "--screenshot=$png", "file:///${page}?$kind"
    }
    $name = if ($kind -eq 'dialog') { 'CPACK_WIX_UI_DIALOG.BMP' } else { 'CPACK_WIX_UI_BANNER.BMP' }
    # Edge has a minimum window height, so render tall and crop to the size WiX expects
    $w, $h = $sizes[$kind].Split(',')
    magick $png -crop "${w}x${h}+0+0" +repage -alpha off -type TrueColor "BMP3:$out\$name"
}
Get-ChildItem $out | ForEach-Object { "$($_.Name) $($_.Length)" }
