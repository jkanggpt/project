# 현재 소스·자산·패키지의 정본과 금지된 분기를 검사합니다.
param([string]$Output='build/reports/audit', [string]$Package='')
$ErrorActionPreference='Stop'
$projectRoot=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..')) # 프로젝트루트(projectRoot)에 [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..')) 값을 저장함
function File-Sha256([string]$FilePath) {
    $stream=[IO.File]::OpenRead([IO.Path]::GetFullPath($FilePath))
    $algorithm=[Security.Cryptography.SHA256]::Create() # algorithm에 [Security.Cryptography.SHA256]::Create() 값을 저장함
    try { return ([BitConverter]::ToString($algorithm.ComputeHash($stream))).Replace('-','').ToLowerInvariant() }
    finally { $algorithm.Dispose(); $stream.Dispose() } # 작업 후 경로·핸들·임시 자원을 정리함
}
Push-Location $projectRoot
try { # 실패 가능한 작업을 실행하고 정리 범위를 보장함
    $outputRoot=[IO.Path]::GetFullPath((Join-Path $projectRoot $Output))
    if (-not $outputRoot.StartsWith($projectRoot+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) { throw '보고서는 프로젝트 내부에 생성해야 합니다.' }
    [IO.Directory]::CreateDirectory($outputRoot) | Out-Null # [IO.Directory]::CreateDirectory($outputRoot) | Out-Null 자료 처리·인자 구성을 수행함
    $manifest=Get-Content -LiteralPath 'game/assets/assets_manifest.json' -Raw -Encoding UTF8 | ConvertFrom-Json
    $art=Get-Content -LiteralPath 'art/art_manifest.json' -Raw -Encoding UTF8 | ConvertFrom-Json
    $expectedAssets=@{} # 기대에셋목록(expectedAssets)에 @{} 값을 저장함
    $expectedInputs=@{}
    $errors=[Collections.Generic.List[string]]::new()
    foreach($a in $manifest.assets) { # foreach($a in $manifest.assets) 항목·조건으로 반복함
        $p='game/assets/'+$a.path
        if ($expectedAssets.ContainsKey($p)) { $errors.Add('중복 자산: '+$p) }
        $expectedAssets[$p]=$a # $expectedAssets[$p]에 $a 값을 저장함
        if (-not (Test-Path -LiteralPath $p -PathType Leaf)) { $errors.Add('자산 누락: '+$p); continue }
        if ((File-Sha256 $p) -ne $a.sha256) { $errors.Add('자산 SHA 불일치: '+$p) } # if ((File-Sha256 $p) -ne $a.sha256) { $errors.Add('자산 SHA 불일치: '+$p) } 조건을 검사함
    }
    foreach($a in $art.source_files) {
        $expectedInputs[$a.path]=$a # $expectedInputs[$a.path]에 $a 값을 저장함
        if (-not (Test-Path -LiteralPath $a.path -PathType Leaf)) { $errors.Add('원본 누락: '+$a.path); continue }
        if ((File-Sha256 $a.path) -ne $a.sha256) { $errors.Add('원본 SHA 불일치: '+$a.path) } # if ((File-Sha256 $a.path) -ne $a.sha256) { $errors.Add('원본 SHA 불일치: '+$a.path) } 조건을 검사함
    }
    # 시작 원장에 기록한 대체 정본도 실제로 존재해야 합니다.
    $ledger=Get-Content -LiteralPath 'docs/audit/files.json' -Raw -Encoding UTF8 | ConvertFrom-Json
    $checkedTargets=@{}
    $externalInputs=[Collections.Generic.List[string]]::new() # 사용자자료(externalInputs)에 [Collections.Generic.List[string]]::new() 값을 저장함
    foreach($record in $ledger.records) {
        if ($record.kind -eq 'user_input') {
            $externalInputs.Add($record.current_path) # $externalInputs.Add($record.current_path) 자료 처리·인자 구성을 수행함
            if ($record.presence -ne 'user_removed_or_moved' -and (Test-Path -LiteralPath $record.current_path -PathType Leaf) -and (File-Sha256 $record.current_path) -ne $record.sha256) { $errors.Add('사용자 원본 SHA 불일치: '+$record.current_path) }
            continue # continue 자료 처리·인자 구성을 수행함
        }
        if (-not $record.target_path) { continue }
        foreach($target in $record.target_path.Split(',')) { # foreach($target in $record.target_path.Split(',')) 항목·조건으로 반복함
            if ($checkedTargets.ContainsKey($target)) { continue }
            $checkedTargets[$target]=$true
            if (-not (Test-Path -LiteralPath $target -PathType Leaf)) { $errors.Add('이관 정본 누락: '+$target) } # if (-not (Test-Path -LiteralPath $target -PathType Leaf)) { $errors.Add('이관 정본 누락: '+$target) } 조건을 검사함
        }
    }
    # Git 무시 규칙과 무관하게 소스 영역을 조사하고 재생성 출력·사용자 자료는 구별합니다.
    $files=@(& rg --files --hidden --no-ignore-vcs -g '!.git/**' -g '!build/**' -g '!artifacts/**' -g '!out/**' -g '!.vs/**' -g '!.vscode/**' -g '!node_modules/**' -g '!제출용/**') # 별도 제출 문서·영상은 게임 정본 조사에서 제외함
    if ($LASTEXITCODE -ne 0) { throw 'rg 파일 조사 실패' }
    $files=@($files | ForEach-Object { $_.Replace('\','/') } | Sort-Object -Unique) # files에 @($files | ForEach-Object { $_.Replace('\','/') } | Sort-Object -Unique) 값을 저장함
    $records=[Collections.Generic.List[object]]::new()
    $historical='v[0-9]{3,}|patch[0-9]+|saves_v[0-9]+|legacy'
    foreach($p in $files) { # foreach($p in $files) 항목·조건으로 반복함
        $item=Get-Item -LiteralPath $p -ErrorAction SilentlyContinue
        if ($null -eq $item) { continue } # 열거 후 사라진 문서 임시 파일은 건너뜀
        if (($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0) { $errors.Add('외부 링크 확인 필요: '+$p); continue }
        $kind='maintained'; $producer='사람이 관리하는 정본'; $consumers=@('프로젝트 관리'); $dynamic=$false # 종류(kind)에 'maintained'; $producer='사람이 관리하는 정본'; $consumers=@('프로젝트 관리'); $dynamic=$false 값을 저장함
        if ($p -in @('AGENTS.md','docs.zip','tools.zip','core.zip','game.zip','tests.zip')) { $kind='user_input'; $producer='사용자가 제공한 원본'; $consumers=@('작업 지침·참고 자료: 소스 설치 제외') }
        elseif ($p -eq 'game/assets/assets_manifest.json') { $kind='asset_registry'; $consumers=@('cmake/Assets.cmake','castle_asset_index','castle_assets_check','Runtime 설치') }
        elseif ($p.StartsWith('.github/')) { $kind='ci'; $consumers=@('GitHub Actions') } # elseif ($p.StartsWith('.github/')) { $kind='ci'; $consumers=@('GitHub Actions') } 자료 처리·인자 구성을 수행함
        elseif ($expectedAssets.ContainsKey($p)) { $kind=$expectedAssets[$p].kind; $producer='castle_art_pipeline'; $consumers=@('assets_manifest','game/src/assets/loader.c','Runtime 설치'); $dynamic=$true }
        elseif ($expectedInputs.ContainsKey($p)) { $kind='art_input'; $producer=$expectedInputs[$p].producer; $consumers=@('castle_art_pipeline') }
        elseif ($p.StartsWith('game/assets/') -and $p -ne 'game/assets/assets_manifest.json') { $errors.Add('미등록 런타임 파일: '+$p) } # elseif ($p.StartsWith('game/assets/') -and $p -ne 'game/assets/assets_manifest.json') { $errors.Add('미등록 런타임 … 자료 처리·인자 구성을 수행함
        elseif ($p.StartsWith('art/sources/')) { $errors.Add('미등록 제작 입력: '+$p) }
        elseif ($p.StartsWith('art/')) { $kind='art_metadata'; $consumers=@('tools/audit_project.ps1','제작·권리 추적') }
        elseif ($p.StartsWith('core/')) { $kind='core'; $consumers=@('castle_core_static','castle_core','castle_core_testing') } # elseif ($p.StartsWith('core/')) { $kind='core'; $consumers=@('castle_core_static','castle_core','castle_core_… 자료 처리·인자 구성을 수행함
        elseif ($p.StartsWith('game/src/')) { $kind='frontend'; $consumers=@('castle_frontend','castle_game') }
        elseif ($p.StartsWith('cli/')) { $kind='console'; $consumers=@('castle_cli','castle_cli_support') }
        elseif ($p.StartsWith('tests/')) { $kind='test'; $consumers=@('CTest') } # elseif ($p.StartsWith('tests/')) { $kind='test'; $consumers=@('CTest') } 자료 처리·인자 구성을 수행함
        elseif ($p.StartsWith('tools/')) { $kind='tool'; $consumers=@('tools/CMakeLists.txt','개발 검증') }
        elseif ($p.StartsWith('game/data/')) { $kind='definition'; $consumers=@('core_defs_load_file','game_session_init','castle_cli','Runtime 설치') }
        elseif ($p.StartsWith('docs/') -or $p.EndsWith('.md')) { $kind='document'; $consumers=@('개발자·플레이어') } # elseif ($p.StartsWith('docs/') -or $p.EndsWith('.md')) { $kind='document'; $consumers=@('개발자·플레이어') } 자료 처리·인자 구성을 수행함
        elseif ($p.StartsWith('cmake/') -or $p.Contains('CMake')) { $kind='build'; $consumers=@('CMake') }
        $isEvidence=($p -in @('docs/audit/files.json','docs/audit/symbols.json','docs/audit/tests.json')) -or $p -eq 'docs/CLEANUP_AUDIT.md' -or $p -eq 'art/recipes/provenance.json' -or $p -eq 'tools/audit_project.ps1'
        if (-not $isEvidence -and $p -match $historical) { $errors.Add('역사적 기능 경로: '+$p) } # if (-not $isEvidence -and $p -match $historical) { $errors.Add('역사적 기능 경로: '+$p) } 조건을 검사함
        if (-not $isEvidence -and $p -match '\.(c|h|cmake|ps1|json|txt)$') {
            $text=Get-Content -LiteralPath $p -Raw -Encoding UTF8
            if ($text -match $historical) { $errors.Add('역사적 기능 식별자: '+$p) } # if ($text -match $historical) { $errors.Add('역사적 기능 식별자: '+$p) } 조건을 검사함
            if ($p -match '\.(c|h)$' -and ($text -match '#\s*include\s*[<"][^>"\r\n]+\.c[>"]' -or $text -match '#\s*define\s+main\b')) { $errors.Add('소스 포함·main 치환: '+$p) }
        }
        if ($p.EndsWith('.c')) { $kind='c_source' } elseif ($p.EndsWith('.h')) { $kind='c_header' } # if ($p.EndsWith('.c')) { $kind='c_source' } elseif ($p.EndsWith('.h')) { $kind='c_header' } 조건을 검사함
        $records.Add([ordered]@{current_path=$p;kind=$kind;size_bytes=$item.Length;sha256=(File-Sha256 $p);producer=$producer;consumers=$consumers;dynamic_reference=$dynamic;status='KEEP';target_path=$p;target_symbol=$null;reason='현재 역할별 정본';evidence=@('CLEANUP_AUDIT.md');build_verified=$false;runtime_verified=$false;package_verified=($Package -ne '');delete_approved=$false})
    }
    if (Test-Path -LiteralPath 'game/src/castle_core.h') { $errors.Add('공개 헤더 복사본') } # if (Test-Path -LiteralPath 'game/src/castle_core.h') { $errors.Add('공개 헤더 복사본') } 조건을 검사함
    if (Test-Path -LiteralPath 'game/src/castle_expansion.h') { $errors.Add('확장 헤더 복사본') }
    if ($Package) {
        $packageRoot=[IO.Path]::GetFullPath($Package) # package 루트폴더(packageRoot)에 [IO.Path]::GetFullPath($Package) 값을 저장함
        $expected=@('castle_game.exe','CREDITS.md','README.md','GRAPHICS.md','art/game_graphics.png','art/game_graphics_tutorial.png','licenses/raylib.txt','licenses/GLFW.txt','assets/assets_manifest.json')
        if ([Environment]::OSVersion.Platform -eq [PlatformID]::Win32NT) { $expected+=@('start-game.cmd','check-graphics.cmd','lighting-review.cmd','benchmark-game.cmd','benchmark-game.ps1') }
        $expected+=@($manifest.assets | ForEach-Object {'assets/'+$_.path}) # $expected+=@($manifest.assets | ForEach-Object {'assets/'+$_.path}) 자료 처리·인자 구성을 수행함
        $expected+=@('buildings.def','traits.def','names.txt','enemies.def','research.def','ranks.def' | ForEach-Object {'data/'+$_})
        $actual=@(Get-ChildItem -LiteralPath $packageRoot -Recurse -File | ForEach-Object {$_.FullName.Substring($packageRoot.Length+1).Replace('\','/')})
        foreach($d in (Compare-Object -ReferenceObject ($expected|Sort-Object) -DifferenceObject ($actual|Sort-Object))) { $errors.Add('패키지 파일 목록 차이: '+$d.InputObject+' '+$d.SideIndicator) } # foreach($d in (Compare-Object -ReferenceObject ($expected|Sort-Object) -DifferenceObject ($actual|S… 항목·조건으로 반복함
        foreach($a in $manifest.assets) { $p=Join-Path $packageRoot ('assets/'+$a.path); if ((Test-Path -LiteralPath $p) -and (File-Sha256 $p) -ne $a.sha256) { $errors.Add('설치 자산 SHA 불일치: '+$a.path) } }
    }
    $records | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $outputRoot 'current_inventory.json') -Encoding UTF8 # $records | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $outputRoot 'current_inventory.json'… 자료 처리·인자 구성을 수행함
    [ordered]@{files=$records.Count;runtime_assets=$manifest.assets.Count;art_inputs=$art.source_files.Count;ledger_targets=$checkedTargets.Count;external_inputs=@($externalInputs.ToArray());errors=@($errors.ToArray());package=$Package} | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $outputRoot 'result.json') -Encoding UTF8
    Write-Host ('정본 조사: '+$records.Count+'파일, 오류 '+$errors.Count)
    if ($errors.Count) { $errors | ForEach-Object {Write-Host $_}; exit 1 } # if ($errors.Count) { $errors | ForEach-Object {Write-Host $_}; exit 1 } 조건을 검사함
} finally { Pop-Location }
