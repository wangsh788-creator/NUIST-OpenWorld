[CmdletBinding()]
param(
    [string[]]$Suite
)

$ErrorActionPreference = 'Stop'
# Keep a fixed order so a clean build fails early on world or input errors.
$all = @(
    'venues', 'academy', 'roam', 'access', 'sim', 'fleet', 'navigation', 'day', 'returns'
    'action', 'court', 'impact', 'score', 'journal', 'library', 'lessons', 'track', 'response'
    'mingde', 'speed', 'feng', 'sync', 'campusbus', 'busui', 'busdesign'
    'bag', 'bag_hud', 'itemart', 'carry', 'pose', 'postures', 'posture_hud', 'posture_input'
    'contacts', 'contacts_map', 'contact_actions', 'contact_hud', 'companions', 'bus_recovery', 'room_saves'
    'break', 'breakcut', 'break-audio', 'break-archive', 'weather', 'precipitation'
    'weather_observation', 'observation_map', 'field_actions', 'observation_hud', 'field-sports'
    'transition', 'field-audio', 'handbook', 'ride', 'waterfront', 'story', 'commons', 'traversal'
    'vault-pose', 'frames', 'drivecamera', 'people', 'lotus_walk', 'oufang', 'landmarks', 'arcade', 'term'
)
if (!$PSBoundParameters.ContainsKey('Suite')) {
    $Suite = $all
}
if (!$Suite) { throw 'Specify at least one test suite.' }
foreach ($name in $Suite) {
    if ($name -notin $all) { throw "Unknown test suite $name" }
}

$complete = 0
foreach ($name in $Suite) {
    Write-Host "[$($complete + 1)/$($Suite.Count)] $name"
    & (Join-Path $PSScriptRoot "test-$name.cmd")
    if ($LASTEXITCODE -ne 0) { throw "Failed test-$name.cmd (exit $LASTEXITCODE)" }
    $complete++
}
Write-Output "Passed $complete native suites."
