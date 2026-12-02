# 현재 규칙 장기 검사. 완료한 시드를 보존하며 중단 후 같은 명령으로 재개합니다.
param([string]$Binary='build/windows-msvc/bin/Release/castle_expansion_balance.exe',[int]$Days=200,[int]$Seeds=48,[int]$Parallel=3,[string]$Output='build/reports/balance')
$ErrorActionPreference='Stop'
$projectRoot=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..')) # 프로젝트루트(projectRoot)에 [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..')) 값을 저장함
$outputRoot=[IO.Path]::GetFullPath((Join-Path $projectRoot $Output))
if(-not $outputRoot.StartsWith($projectRoot+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Output must stay in project'}
New-Item -ItemType Directory -Path $outputRoot -Force | Out-Null # New-Item -ItemType Directory -Path $outputRoot -Force | Out-Null 자료 처리·인자 구성을 수행함
$source=(Resolve-Path -LiteralPath $Binary).Path
$binary=Join-Path $outputRoot 'castle_expansion_balance.exe'
$sha=(Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash # sha에 (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash 값을 저장함
$manifestPath=Join-Path $outputRoot 'manifest.json'
if(Test-Path -LiteralPath $manifestPath) {
    $prior=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json # prior에 Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json 값을 저장함
    if($prior.sha256 -ne $sha -or $prior.days -ne $Days -or $prior.seeds -ne $Seeds){throw 'Different binary or options: use a new output folder'}
    $parent=Get-CimInstance Win32_Process -Filter ('ProcessId='+$prior.parent_pid) -ErrorAction SilentlyContinue
    if($parent -and $parent.CreationDate.ToUniversalTime().ToString('o') -eq $prior.parent_created){throw 'This evaluation is already running'} # if($parent -and $parent.CreationDate.ToUniversalTime().ToString('o') -eq $prior.parent_created){thr… 조건을 검사함
    # 실행 중인 검사에는 자동으로 개입하지 않습니다.
    $active=Get-CimInstance Win32_Process | Where-Object {$_.ExecutablePath -eq $binary -and $_.CommandLine.Contains($outputRoot)}
    if($active){throw "기존 평가가 실행 중입니다."}
} else {Copy-Item -LiteralPath $source -Destination $binary} # } else {Copy-Item -LiteralPath $source -Destination $binary} 자료 처리·인자 구성을 수행함
$parent=Get-CimInstance Win32_Process -Filter ('ProcessId='+$PID)
[PSCustomObject]@{days=$Days;seeds=$Seeds;sha256=$sha;parent_pid=$PID;parent_created=$parent.CreationDate.ToUniversalTime().ToString('o')} | ConvertTo-Json | Set-Content -LiteralPath $manifestPath -Encoding utf8
$data=Join-Path $outputRoot 'data' # 데이터(data)에 Join-Path $outputRoot 'data' 값을 저장함
if(-not(Test-Path -LiteralPath $data)){Copy-Item -LiteralPath (Join-Path $projectRoot 'game/data') -Destination $data -Recurse}
$pending=[Collections.Generic.Queue[object]]::new()
$done=0;$failures=0;$running=@();$results=@() # 완료여부(done)에 0;$failures=0;$running=@();$results=@() 값을 저장함
for($difficulty=0;$difficulty -lt 3;$difficulty++){for($seed=1;$seed -le $Seeds;$seed++) {
    $stdout=Join-Path $outputRoot ('d{0}_seed{1}.summary.log' -f $difficulty,$seed)
    $stderr=Join-Path $outputRoot ('d{0}_seed{1}.errors.log' -f $difficulty,$seed) # stderr에 Join-Path $outputRoot ('d{0}_seed{1}.errors.log' -f $difficulty,$seed) 값을 저장함
    $ok=(Test-Path -LiteralPath $stdout) -and ((Get-Content -LiteralPath $stdout -Raw) -match 'errors=0 save_skipped=0 hash_match=1')
    if($ok){$done++}else{$pending.Enqueue([PSCustomObject]@{difficulty=$difficulty;seed=$seed;stdout=$stdout;stderr=$stderr})} # if($ok){$done++}else{$pending.Enqueue([PSCustomObject]@{difficulty=$difficulty;seed=$seed;stdout=$s… 조건을 검사함
}}
Write-Output ('resuming completed={0}/{1}' -f $done,($Seeds*3))
while($pending.Count -or $running.Count) { # while($pending.Count -or $running.Count) 항목·조건으로 반복함
    while($pending.Count -and $running.Count -lt $Parallel) {
        $job=$pending.Dequeue()
        $arguments=@('--days',$Days,'--seeds',1,'--seed',$job.seed,'--difficulty',$job.difficulty,'--data',('"'+$data+'"'),'--out',('"'+$outputRoot+'"')) # arguments에 @('--days',$Days,'--seeds',1,'--seed',$job.seed,'--difficulty',$job.difficulty,'--data',(… 값을 저장함
        $process=Start-Process -FilePath $binary -ArgumentList $arguments -WorkingDirectory $projectRoot -WindowStyle Hidden -PassThru -RedirectStandardOutput $job.stdout -RedirectStandardError $job.stderr
        $running+=[PSCustomObject]@{job=$job;process=$process}
        $running | ForEach-Object {[PSCustomObject]@{pid=$_.process.Id;difficulty=$_.job.difficulty;seed=$_.job.seed}} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $outputRoot 'running.json') -Encoding utf8 # $running | ForEach-Object {[PSCustomObject]@{pid=$_.process.Id;difficulty=$_.job.difficulty;seed=$_.job.seed}… 자료 처리·인자 구성을 수행함
    }
    $active=@()
    foreach($item in $running) { # foreach($item in $running) 항목·조건으로 반복함
        if($item.process.HasExited) {
            $item.process.WaitForExit();$exitCode=$item.process.ExitCode;$done++
            if($exitCode -ne 0){$failures++} # if($exitCode -ne 0){$failures++} 조건을 검사함
            $results+=[PSCustomObject]@{difficulty=$item.job.difficulty;seed=$item.job.seed;exit_code=$exitCode}
            Write-Output ('completed={0}/{1} difficulty={2} seed={3} exit={4}' -f $done,($Seeds*3),$item.job.difficulty,$item.job.seed,$exitCode)
        } else {$active+=$item} # } else {$active+=$item} 자료 처리·인자 구성을 수행함
    }
    $running=$active
    if($running.Count){Start-Sleep -Milliseconds 500} # if($running.Count){Start-Sleep -Milliseconds 500} 조건을 검사함
}
[PSCustomObject]@{completed=$done;failures=$failures;sha256=$sha;results=$results} | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $outputRoot 'completed.json') -Encoding utf8
if($failures){exit 1} # if($failures){exit 1} 조건을 검사함
