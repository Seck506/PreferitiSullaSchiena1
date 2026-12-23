# Compila la mod e crea PreferitiSullaSchiena.zip, pronto per il mod manager.
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

function Run([string]$exe, [string[]]$arguments) {
    & $exe @arguments
    if ($LASTEXITCODE -ne 0) { throw "Errore durante: $exe $($arguments -join ' ')" }
}

if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
    throw "Manca Git: scaricalo da https://git-scm.com"
}

$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmake) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $vs = & $vswhere -latest -products * -property installationPath
        $candidate = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
        if (Test-Path $candidate) { $cmake = $candidate }
    }
}
if (-not $cmake) {
    throw "Manca Visual Studio con il componente 'Sviluppo di applicazioni desktop con C++'"
}

$baseline = (Get-Content vcpkg.json -Raw | ConvertFrom-Json).'builtin-baseline'
$vcpkg = Join-Path $PSScriptRoot "vcpkg"
if (-not (Test-Path "$vcpkg\.git")) {
    Run git @("clone", "https://github.com/microsoft/vcpkg", $vcpkg)
}
Run git @("-C", $vcpkg, "checkout", "--quiet", $baseline)
if (-not (Test-Path "$vcpkg\vcpkg.exe")) {
    Run "$vcpkg\bootstrap-vcpkg.bat" @("-disableMetrics")
}
$env:VCPKG_ROOT = $vcpkg

Run $cmake @("-S", ".", "-B", "build", "-A", "x64",
    "-DCMAKE_TOOLCHAIN_FILE=$vcpkg/scripts/buildsystems/vcpkg.cmake",
    "-DVCPKG_TARGET_TRIPLET=x64-windows-static-md",
    "-DVCPKG_HOST_TRIPLET=x64-windows-static-md")
Run $cmake @("--build", "build", "--config", "Release", "--target", "PreferitiSullaSchiena")

if (Test-Path package) { Remove-Item package -Recurse -Force }
New-Item -ItemType Directory package | Out-Null
Copy-Item dist\* package -Recurse
Copy-Item build\Release\PreferitiSullaSchiena.dll package\SKSE\Plugins\
$docs = "package\Docs\PreferitiSullaSchiena"
$source = "package\Source\PreferitiSullaSchiena"
New-Item -ItemType Directory $docs, $source | Out-Null
$legal = "LICENSE.txt", "LICENSE-EXCEPTIONS.md", "README.txt"
Copy-Item $legal $docs
Copy-Item ($legal + "LEGGIMI.md", "CMakeLists.txt", "vcpkg.json", "build.ps1", "Compila.bat", "src", "dist", "test") $source -Recurse
Compress-Archive package\* PreferitiSullaSchiena.zip -Force
Write-Host "Fatto: PreferitiSullaSchiena.zip" -ForegroundColor Green
