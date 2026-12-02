# 저장소에서 실행하는 MSVC 빌드·전체 검사입니다. GPU가 있는 Windows에서 실행합니다.
param([string]$Repository = (Join-Path $PSScriptRoot '../..'))
$ErrorActionPreference = 'Stop'
Push-Location ([IO.Path]::GetFullPath($Repository)) # 작업 기준 폴더를 프로젝트 경로로 옮김
try {
    & cmake --preset windows-msvc -DCASTLE_WERROR=ON -DCASTLE_GPU_TESTS=ON
    if ($LASTEXITCODE -ne 0) { throw 'MSVC 구성 실패' } # if ($LASTEXITCODE -ne 0) { throw 'MSVC 구성 실패' } 조건을 검사함
    & cmake --build --preset windows-msvc
    if ($LASTEXITCODE -ne 0) { throw 'MSVC 빌드 실패' }
    & ctest --preset windows-msvc --output-on-failure # 등록된 자동 검사를 실행함
    if ($LASTEXITCODE -ne 0) { throw 'MSVC 전체 검사 실패' }
} finally {
    Pop-Location # 호출 전 작업 폴더로 돌아감
}
