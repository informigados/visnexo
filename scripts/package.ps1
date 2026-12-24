$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."
New-Item -ItemType Directory -Force out/Visnexo-1.5.0 | Out-Null
Copy-Item out/build/Release/Visnexo.exe out/Visnexo-1.5.0
New-Item -ItemType Directory -Force out/Visnexo-1.5.0/models | Out-Null
Copy-Item out/build/Release/models/yolox_s.onnx out/Visnexo-1.5.0/models
Copy-Item out/build/Release/onnxruntime.dll,out/build/Release/DirectML.dll out/Visnexo-1.5.0
Copy-Item .deps/directml/LICENSE.txt out/Visnexo-1.5.0/DirectML-LICENSE.txt
Copy-Item .deps/directml/ThirdPartyNotices.txt out/Visnexo-1.5.0/DirectML-ThirdPartyNotices.txt
Copy-Item .deps/dml/LICENSE out/Visnexo-1.5.0/ONNX-Runtime-LICENSE.txt
Copy-Item .deps/dml/ThirdPartyNotices.txt out/Visnexo-1.5.0/ONNX-ThirdPartyNotices.txt
Copy-Item LICENSE,THIRD_PARTY_NOTICES.md out/Visnexo-1.5.0
New-Item -ItemType Directory -Force out/Visnexo-1.5.0/licenses | Out-Null
Copy-Item licenses/*.txt out/Visnexo-1.5.0/licenses
New-Item -ItemType Directory -Force out/Visnexo-1.5.0/licenses/OpenCV | Out-Null
Copy-Item .deps/opencv/build/etc/licenses/* out/Visnexo-1.5.0/licenses/OpenCV -Recurse -Force
Copy-Item .deps/opencv/build/x64/vc16/bin/opencv_world4100.dll,.deps/opencv/build/x64/vc16/bin/opencv_videoio_ffmpeg4100_64.dll out/Visnexo-1.5.0
Copy-Item .deps/opencv/build/LICENSE out/Visnexo-1.5.0/OpenCV-LICENSE.txt
$env:Path="$PWD\.deps\bin;$env:Path"
& .deps/bin/windeployqt.exe --release --no-translations --no-compiler-runtime --no-opengl-sw --qmldir ui --include-plugins qsqlite out/Visnexo-1.5.0/Visnexo.exe
if ($LASTEXITCODE) { throw 'windeployqt' }
if (!(Test-Path -LiteralPath 'out/Visnexo-1.5.0/platforms/qwindows.dll' -PathType Leaf)) { throw 'Windows platform plugin is missing from the package' }
$redist=Get-ChildItem 'C:\Program Files\Microsoft Visual Studio\18\*\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT' -Directory | Sort-Object FullName -Descending | Select-Object -First 1
if (!$redist) { throw 'MSVC CRT' }
Copy-Item "$($redist.FullName)/*.dll" out/Visnexo-1.5.0
& "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe" /Qp installer/windows.iss
if ($LASTEXITCODE) { throw 'Inno Setup' }
