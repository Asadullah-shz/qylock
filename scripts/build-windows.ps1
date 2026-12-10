[CmdletBinding()] param([ValidateSet("win-x64","win-arm64")][string]$Runtime="win-x64",[switch]$SkipInstaller)
$ErrorActionPreference="Stop"
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root "src/Qylock.Windows/Qylock.Windows.csproj"
$publish=Join-Path $root "artifacts/publish/$Runtime"
$zip=Join-Path $root "artifacts/Qylock-Windows-$Runtime-portable.zip"
dotnet publish $project -c Release -r $Runtime --self-contained true -p:PublishSingleFile=true -p:IncludeNativeLibrariesForSelfExtract=true -p:EnableCompressionInSingleFile=true -o $publish
if($LASTEXITCODE -ne 0){throw "dotnet publish failed"}
& (Join-Path $PSScriptRoot "validate-windows-package.ps1") -PackageDirectory $publish
New-Item -ItemType Directory -Force (Split-Path -Parent $zip)|Out-Null
if(Test-Path $zip){Remove-Item $zip -Force}
Compress-Archive -Path (Join-Path $publish "*") -DestinationPath $zip -CompressionLevel Optimal
if(-not $SkipInstaller){$iscc=Get-Command ISCC.exe -ErrorAction SilentlyContinue;if($iscc){& $iscc.Source "/DAppVersion=0.1.0" "/DPublishDir=$publish" (Join-Path $root "installer/qylock-windows.iss");if($LASTEXITCODE -ne 0){throw "Inno Setup failed"}}else{Write-Warning "Inno Setup 6 not found; portable ZIP was built."}}
Write-Host "Portable package: $zip"