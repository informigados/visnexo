$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot/.."
New-Item -ItemType Directory -Force .deps | Out-Null
Push-Location .deps
function Get-VerifiedPackage($url, $file, $hash) {
    if (!(Test-Path $file)) {
        curl.exe -fsSL --retry 3 $url -o $file
        if ($LASTEXITCODE) { throw $url }
    }
    if ((Get-FileHash $file).Hash -ne $hash) { throw "SHA256: $file" }
}
New-Item -ItemType Directory -Force dml,directml | Out-Null
Get-VerifiedPackage 'https://api.nuget.org/v3-flatcontainer/microsoft.ml.onnxruntime.directml/1.22.0/microsoft.ml.onnxruntime.directml.1.22.0.nupkg' dml.zip 29F9872D786236B79AA83F94482F3A17C14297E4833768D6D0ED4883EE732E60
Get-VerifiedPackage 'https://api.nuget.org/v3-flatcontainer/microsoft.ai.directml/1.15.4/microsoft.ai.directml.1.15.4.nupkg' directml.zip 4E7CB7DDCE8CF837A7A75DC029209B520CA0101470FCDF275C1F49736A3615B9
tar.exe -xf dml.zip -C dml
if ($LASTEXITCODE) { throw 'ONNX Runtime' }
tar.exe -xf directml.zip -C directml
if ($LASTEXITCODE) { throw 'DirectML' }
New-Item -ItemType Directory -Force ../models | Out-Null
Get-VerifiedPackage 'https://github.com/Megvii-BaseDetection/YOLOX/releases/download/0.1.1rc0/yolox_s.onnx' ../models/yolox_s.onnx C5C2D13E59AE883E6AF3B45DAEA64AF4833A4951C92D116EC270D9DDBE998063
Get-VerifiedPackage 'https://github.com/opencv/opencv/releases/download/4.10.0/opencv-4.10.0-windows.exe' cv.exe BFF38466091C313DAC21A0B73EEA8278316A89C1D434C6F0B10697E087670168
tar.exe -xf cv.exe opencv/build
if ($LASTEXITCODE) { throw 'OpenCV' }
$packages = @{
    qtbase='41688269FAC0565DB956C66D9EECAE777D16197E0C02CD81B88640C1F5D73D3F'
    qtdeclarative='C2F9F481BF6E8FB004530F20B820FBC77D4EE6DCCA24D1EA1D1863D99C5DABF1'
    qtsvg='48D1D798894CBF8696A0010FCFDEAFEA652B35159C56EA2060EE85CE3D0048F7'
    qttools='76AC7B8C86CA72B6608F1D41EE848AEAB19663536990B4968CE52DB8EC980BC3'
}
$base='https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/qt6_683/qt6_683/qt.qt6.683.win64_msvc2022_64/'
foreach ($mod in $packages.Keys) {
    Get-VerifiedPackage "$base/6.8.3-0-202503201308$mod-Windows-Windows_11_23H2-MSVC2022-Windows-Windows_11_23H2-X86_64.7z" "$mod.7z" $packages[$mod]
    tar.exe -xf "$mod.7z"
    if ($LASTEXITCODE) { throw $mod }
}
$rev=(Get-Content ../vcpkg.json -Raw | ConvertFrom-Json).'builtin-baseline'
if (!(Test-Path vcpkg)) { git clone --depth 1 https://github.com/microsoft/vcpkg }
git -C vcpkg fetch --depth 1 origin $rev
git -C vcpkg checkout --detach $rev
if ($LASTEXITCODE) { throw 'vcpkg' }
.\vcpkg\bootstrap-vcpkg.bat -disableMetrics
if ($LASTEXITCODE) { throw 'bootstrap' }
Pop-Location
.\.deps\vcpkg\vcpkg.exe install --triplet x64-windows --disable-metrics
if ($LASTEXITCODE) { throw 'vcpkg install' }