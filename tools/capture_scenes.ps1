# 현재 실행 파일의 실제 화면을 사용자 저장과 분리해 촬영합니다.
param(
 [Parameter(Mandatory=$true)][string]$Game,
 [string]$Output='build/reports/screens', # [string]$Output='build/reports/screens' 자료 처리·인자 구성을 수행함
 [string[]]$Sizes=@('800x600','1024x768','1440x900','1920x1080'),
 [string[]]$Scenes=@('title','merchant','clinic','lighthouse','smallboat','windmill','irrigated','fishing','largeboat','household','forecast','roads','facilities','rank_requirements','alerts','cards_high','gates')
) # 현재 자료·함수·반복 범위를 마침
$ErrorActionPreference='Stop'
$projectRoot=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$outputRoot=[IO.Path]::GetFullPath((Join-Path $projectRoot $Output)) # 출력루트(outputRoot)에 [IO.Path]::GetFullPath((Join-Path $projectRoot $Output)) 값을 저장함
if(-not $outputRoot.StartsWith($projectRoot+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw '출력은 작업공간 안이어야 합니다.'}
$binary=(Resolve-Path -LiteralPath $Game).Path
New-Item -ItemType Directory -Path $outputRoot -Force | Out-Null # New-Item -ItemType Directory -Path $outputRoot -Force | Out-Null 자료 처리·인자 구성을 수행함
foreach($size in $Sizes){
 if($size -notmatch '^(\d+)x(\d+)$'){throw '잘못된 해상도'}
 $width=$Matches[1];$height=$Matches[2] # 너비(width)에 $Matches[1];$height=$Matches[2] 값을 저장함
 foreach($scene in $Scenes){
  if($scene -notmatch '^[a-z_]+$'){throw '잘못된 장면 이름'}
  $prefix=Join-Path $outputRoot ($scene+'_'+$size) # prefix에 Join-Path $outputRoot ($scene+'_'+$size) 값을 저장함
  $arguments=@('--screenshot',('"'+$prefix+'.png"'),'--screen',$scene,'--width',$width,'--height',$height,'--no-audio','--save-dir',('"'+(Join-Path $outputRoot 'saves')+'"'))
  $process=Start-Process -FilePath $binary -ArgumentList $arguments -WorkingDirectory $projectRoot -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput ($prefix+'.log') -RedirectStandardError ($prefix+'.err')
  if($process.ExitCode -ne 0){throw ('화면 검사 실패: '+$scene+' '+$size)} # if($process.ExitCode -ne 0){throw ('화면 검사 실패: '+$scene+' '+$size)} 조건을 검사함
  Write-Output ($scene+' '+$size+' 완료') # Write-Output ($scene+' '+$size+' 완료') 자료 처리·인자 구성을 수행함
 }
}
