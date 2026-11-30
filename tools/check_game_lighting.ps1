param([string]$Directory='build/reports/expansion/world_audit')
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$result=@()
for($mode=0;$mode -lt 4;$mode++) {
 $noon=[Drawing.Bitmap]::new([IO.Path]::GetFullPath((Join-Path $Directory ('world_{0:D3}.png' -f (64+$mode*16)))))
 $night=[Drawing.Bitmap]::new([IO.Path]::GetFullPath((Join-Path $Directory ('world_{0:D3}.png' -f (128+$mode*16)))))
 try {
  $daySum=0.0;$nightSum=0.0
  for($y=300;$y -lt 600;$y+=7){for($x=1050;$x -lt 1220;$x+=7){
    $d=$noon.GetPixel($x,$y);$n=$night.GetPixel($x,$y)
    $daySum+=$d.R*.2126+$d.G*.7152+$d.B*.0722;$nightSum+=$n.R*.2126+$n.G*.7152+$n.B*.0722
  }}
  $ratio=$nightSum/$daySum
  $result+=[PSCustomObject]@{mode=$mode;night_day_ratio=$ratio;pass=([Math]::Abs($ratio-.42) -le .05)}
 } finally{$noon.Dispose();$night.Dispose()}
}
$result | ConvertTo-Json | Set-Content (Join-Path $Directory 'night_ratio.json') -Encoding utf8
$result | Format-Table
if(@($result | Where-Object {-not $_.pass}).Count){exit 1}
