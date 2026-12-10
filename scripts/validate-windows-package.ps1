[CmdletBinding()] param([Parameter(Mandatory=$true)][string]$PackageDirectory)
$ErrorActionPreference="Stop"
$exe=Join-Path $PackageDirectory "Qylock.Windows.exe"
$themes=Join-Path $PackageDirectory "Themes"
if(-not(Test-Path $exe)){throw "Published executable is missing: $exe"}
if(-not(Test-Path $themes)){throw "Theme payload directory is missing: $themes"}
$metadata=@(Get-ChildItem $themes -Recurse -File -Filter "metadata.desktop")
$previews=@(Get-ChildItem $themes -Recurse -File | Where-Object {$_.Name -in @("preview.jpg","preview.png")})
if($metadata.Count -eq 0){throw "No theme metadata files were published"}
if($metadata.Count -ne $previews.Count){throw "Theme metadata/preview count mismatch: $($metadata.Count) metadata, $($previews.Count) previews"}
$unexpected=@(Get-ChildItem $themes -Recurse -File | Where-Object {$_.Extension -in @(".mp4",".qml")})
if($unexpected.Count -gt 0){throw "Source/video payload unexpectedly included; expected a lightweight preview package"}
Write-Host "Package validation passed: $($metadata.Count) theme entries, $($previews.Count) previews, no QML/video payload."
