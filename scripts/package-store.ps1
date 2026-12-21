param(
    [Parameter(Mandatory=$true)][string]$IdentityName,
    [Parameter(Mandatory=$true)][string]$Publisher,
    [string]$PublisherDisplayName='INformigados',
    [string]$OutputPath
)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."

$packageVersion=[regex]::Match((Get-Content CMakeLists.txt -Raw),'project\(Visnexo VERSION (\d+\.\d+\.\d+)').Groups[1].Value
if(!$packageVersion){throw 'Visnexo version is missing from CMakeLists.txt'}
$packageSource=(Resolve-Path "out/Visnexo-$packageVersion").Path
$app=Get-Item "$packageSource/Visnexo.exe"
if($app.VersionInfo.ProductVersion -ne $packageVersion -or !(Test-Path "$packageSource/platforms/qwindows.dll")){
    throw 'Build the matching Windows distribution with scripts/package.ps1 first.'
}
if(!$OutputPath){$OutputPath="out/Visnexo-$packageVersion-windows-x64.msix"}
$OutputPath=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputPath)

$sdkRoot=Join-Path ${env:ProgramFiles(x86)} 'Windows Kits/10/bin'
$makeAppx=Get-ChildItem "$sdkRoot/*/x64/makeappx.exe" -File | Sort-Object FullName -Descending | Select-Object -First 1
if(!$makeAppx){throw 'MakeAppx from the Windows SDK is required.'}

$work=(New-Item -Path (Join-Path (Resolve-Path out).Path ('msix-'+[guid]::NewGuid().ToString('N'))) -ItemType Directory).FullName
try {
    [xml]$manifest=Get-Content installer/AppxManifest.xml -Raw
    $manifest.Package.Identity.Name=$IdentityName
    $manifest.Package.Identity.Publisher=$Publisher
    $manifest.Package.Identity.Version="$packageVersion.0"
    $manifest.Package.Properties.PublisherDisplayName=$PublisherDisplayName
    $manifest.Save("$work/AppxManifest.xml")
    $mapping=[System.Collections.Generic.List[string]]::new()
    $mapping.Add('[Files]')
    $mapping.Add(('"{0}\AppxManifest.xml" "AppxManifest.xml"' -f $work))
    foreach($file in Get-ChildItem -LiteralPath $packageSource -File -Recurse){
        $relative=$file.FullName.Substring($packageSource.Length+1)
        $mapping.Add(('"{0}" "{1}"' -f $file.FullName,$relative))
    }
    Add-Type -AssemblyName System.Drawing
    $icon=[System.Drawing.Image]::FromFile((Resolve-Path 'images/app/app.png').Path)
    try {
        foreach($logo in @(@{Name='StoreLogo';Size=50},@{Name='Square150x150Logo';Size=150},@{Name='Square44x44Logo';Size=44})){
            $bitmap=[System.Drawing.Bitmap]::new($logo.Size,$logo.Size)
            try {
                $drawing=[System.Drawing.Graphics]::FromImage($bitmap)
                try {
                    $drawing.InterpolationMode=[System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
                    $drawing.DrawImage($icon,0,0,$logo.Size,$logo.Size)
                } finally {$drawing.Dispose()}
                $logoPath=Join-Path $work ($logo.Name+'.png')
                $bitmap.Save($logoPath,[System.Drawing.Imaging.ImageFormat]::Png)
                $mapping.Add(('"{0}" "Assets\{1}.png"' -f $logoPath,$logo.Name))
            } finally {$bitmap.Dispose()}
        }
    } finally {$icon.Dispose()}
    $map=Join-Path $work 'mapping.txt'
    $mapping | Set-Content -LiteralPath $map -Encoding Unicode
    & $makeAppx.FullName pack /f $map /p $OutputPath /o
    if($LASTEXITCODE){throw 'MakeAppx could not validate or create the MSIX.'}
} finally {
    $resolved=(Resolve-Path -LiteralPath $work).Path
    $outPath=(Resolve-Path -LiteralPath out).Path
    if([System.IO.Path]::GetDirectoryName($resolved) -eq $outPath){Remove-Item -LiteralPath $resolved -Recurse -Force}
}
