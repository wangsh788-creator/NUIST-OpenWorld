[CmdletBinding()]
param([Parameter(Mandatory)][string]$LogText)

# Only accept one tree impact, inside its own shot. The offline mix uses
# the physics frame, which can move when a road or a collision shape changes.
$cut = [regex]::Match($LogText, 'N219 FILM impacttree1 frames (\d+) - (\d+)')
$end = $LogText.IndexOf('N219 FILM END impacttree1 ', [StringComparison]::Ordinal)
$contacts = [regex]::Matches($LogText, 'N219 CUE contact (\d+) kind=(\d+)\b')
if (!$cut.Success -or $contacts.Count -ne 1) {
    throw 'Expected one contact in the tree impact shot.'
}

$cue = $contacts[0]
$frame = [int]$cue.Groups[1].Value
if ($cue.Groups[2].Value -ne '1' -or $cue.Index -le $cut.Index -or $cue.Index -ge $end -or
    $frame -lt [int]$cut.Groups[1].Value -or $frame -gt [int]$cut.Groups[2].Value) {
    throw 'The tree impact cue does not match the recorded shot.'
}
return $frame
