# Abre o README.md renderizado no estilo do GitHub (claro e escuro), sem publicar nada.
# Uso: .\scripts\readme-preview\preview.ps1   (Ctrl+C encerra o servidor local)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$repo = Resolve-Path (Join-Path $here '..\..')
$vendor = Join-Path $here 'vendor'

$files = @{
    'marked.umd.js'            = 'https://cdn.jsdelivr.net/npm/marked@18.4.0/lib/marked.umd.js'
    'github-markdown-light.css' = 'https://cdn.jsdelivr.net/npm/github-markdown-css@5.9.0/github-markdown-light.css'
    'github-markdown-dark.css'  = 'https://cdn.jsdelivr.net/npm/github-markdown-css@5.9.0/github-markdown-dark.css'
}
New-Item -ItemType Directory -Force $vendor | Out-Null
foreach ($name in $files.Keys) {
    $target = Join-Path $vendor $name
    if (-not (Test-Path $target)) {
        Write-Host "baixando $name"
        & curl.exe -sSfL -o $target $files[$name]
        if ($LASTEXITCODE -ne 0) { throw "falhou ao baixar $name" }
    }
}

$port = 8917
$url = "http://127.0.0.1:$port/scripts/readme-preview/"
Write-Host "preview em $url"
Start-Process $url
python -m http.server $port --bind 127.0.0.1 --directory $repo
