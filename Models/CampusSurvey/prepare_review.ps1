# Assemble the offline review inputs from verified UE takes and local aerials.
[CmdletBinding()]
param(
    [string]$Data = '.work/locale19/review',
    [string]$Photos = '.work/locale19/references',
    [string]$EarlierPhotos = '.work/survey19/review',
    [string]$OldSites = 'Review/Native-loc19Past',
    [string]$OldSurvey = 'Review/Native-SurveyD19Old',
    [string]$NewSites = 'Review/Native-loc19Zip',
    [string]$NewSurvey = 'Review/Native-loc19ZipSurvey',
    [string]$Ffmpeg
)

$ErrorActionPreference = 'Stop'
if (-not $Ffmpeg) {
    $bin = Get-ChildItem "$PSScriptRoot/../../.work/py/imageio_ffmpeg/binaries/*ffmpeg*.exe" -ErrorAction SilentlyContinue |
        Select-Object -First 1
    $Ffmpeg = if ($bin) { $bin.FullName } else { (Get-Command ffmpeg -CommandType Application).Source }
}
$null = New-Item -ItemType Directory -Force -Path $Data
$Data = (Resolve-Path -LiteralPath $Data).Path

function Write-ReviewPhoto([string]$From, [string]$To, [string]$Filter) {
    & $Ffmpeg -nostdin -hide_banner -loglevel error -y -i $From -vf $Filter -frames:v 1 -q:v 2 $To
    if ($LASTEXITCODE -or !(Test-Path -LiteralPath $To -PathType Leaf)) { throw "Cannot prepare $To" }
}

$shots = Import-PowerShellDataFile -LiteralPath "$PSScriptRoot/../../tools/review-shots.psd1"
foreach ($version in 'before', 'after') {
    $folder = Join-Path $Data $version
    $null = New-Item -ItemType Directory -Path $folder -Force
    foreach ($suite in 'Landmarks', 'Survey') {
        if ($suite -eq 'Landmarks') {
            $take = if ($version -eq 'before') { $OldSites } else { $NewSites }
        } else {
            $take = if ($version -eq 'before') { $OldSurvey } else { $NewSurvey }
        }
        foreach ($name in $shots[$suite]) {
            if ($name -notmatch '^survey\w+-clean$') { continue }
            Write-ReviewPhoto "$take/$name.png" "$folder/$name.jpg" 'format=yuvj420p'
        }
    }
    $count = @(Get-ChildItem -LiteralPath $folder -Filter 'survey*-clean.jpg').Count
    if ($count -ne 43) { throw "Expected 43 pictures in $folder, got $count" }
    Write-Output "Prepared $count $version views"
}
foreach ($name in 'view43','view44','detail43','detail47') {
    $src = (Resolve-Path -LiteralPath "$EarlierPhotos/$name.jpg").Path
    $dst = Join-Path $Data "$name.jpg"
    if ($src -ne $dst) { Copy-Item -LiteralPath $src -Destination $dst }
}
$alignment = Get-Content -LiteralPath "$PSScriptRoot/overhead.json" -Encoding utf8 -Raw | ConvertFrom-Json
foreach ($id in 'union40','theatre40','district45','pair48') {
    $number = $id.Substring($id.Length-2)
    $crop = if ($id -eq 'pair48') { '2100:1472:1836:4620' } else { $alignment.$id.crop -join ':' }
    Write-ReviewPhoto "$Photos/a$number.jpg" "$Data/$id.jpg" "crop=$crop,scale=1400:-2"
}
