$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."
$env:Path="$PWD\.deps\bin;$PWD\.deps\opencv\build\x64\vc16\bin;$env:Path"
$env:QT_QPA_FONTDIR="$env:WINDIR\Fonts"
cmake --preset windows
if ($LASTEXITCODE) { throw 'CMake' }
cmake --build --preset windows --parallel 3
if ($LASTEXITCODE) { throw 'MSBuild' }
ctest --preset windows -V
if ($LASTEXITCODE) { throw 'CTest' }