[CmdletBinding()] param([ValidateSet("win-x64")][string]$Runtime="win-x64",[switch]$SkipInstaller)
$ErrorActionPreference="Stop"
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root "src/Qylock.Windows/Qylock.Windows.csproj"
$publish=Join-Path $root "artifacts/publish/$Runtime"
$qtBuild=Join-Path $root "artifacts/qt-build"
$qtOut=Join-Path $root "artifacts/qt-host"
$zip=Join-Path $root "artifacts/Qylock-Windows-$Runtime-portable.zip"
if(-not (Get-Command cmake -ErrorAction SilentlyContinue)){throw "CMake is required to build the Qt Quick host"}
cmake -S (Join-Path $root "qt-host") -B $qtBuild -DCMAKE_PREFIX_PATH="$env:QT_ROOT_DIR"
if($LASTEXITCODE -ne 0){throw "Qt CMake configure failed"}
cmake --build $qtBuild --config Release
if($LASTEXITCODE -ne 0){throw "Qt Quick host compilation failed"}
$hostExe=Join-Path $qtOut "Qylock.ThemeHost.exe"
if(-not (Test-Path $hostExe)){$hostExe=Join-Path $qtBuild "bin/Qylock.ThemeHost.exe"}
if(-not (Test-Path $hostExe)){throw "Qt Quick host executable was not produced"}
$windeploy=Get-Command windeployqt.exe -ErrorAction SilentlyContinue
if(-not $windeploy){throw "windeployqt.exe was not found; install the Qt MSVC kit"}
& $windeploy.Source --release --qmldir $root --dir $qtOut $hostExe
if($LASTEXITCODE -ne 0){throw "Qt runtime deployment failed"}
$env:QT_QPA_PLATFORM="offscreen"
& $hostExe --validate-all (Join-Path $root "themes")
if($LASTEXITCODE -ne 0){throw "One or more upstream QML themes failed import/syntax validation"}
Remove-Item Env:\QT_QPA_PLATFORM -ErrorAction SilentlyContinue
dotnet publish $project -c Release -r $Runtime --self-contained true -p:PublishSingleFile=true -p:IncludeNativeLibrariesForSelfExtract=true -p:EnableCompressionInSingleFile=true -o $publish
if($LASTEXITCODE -ne 0){throw "dotnet publish failed"}
& (Join-Path $PSScriptRoot "validate-windows-package.ps1") -PackageDirectory $publish
if($LASTEXITCODE -ne 0){throw "Windows package validation failed"}
Copy-Item (Join-Path $qtOut "*") $publish -Recurse -Force
if(Test-Path $zip){Remove-Item $zip -Force}
Compress-Archive -Path (Join-Path $publish "*") -DestinationPath $zip -CompressionLevel Optimal
if(-not $SkipInstaller){$iscc=Get-Command ISCC.exe -ErrorAction SilentlyContinue;if($iscc){& $iscc.Source "/DAppVersion=0.2.0" "/DPublishDir=$publish" (Join-Path $root "installer/qylock-windows.iss");if($LASTEXITCODE -ne 0){throw "Inno Setup failed"}}else{Write-Warning "Inno Setup 6 not found; portable ZIP was built."}}
Write-Host "Portable package: $zip"
