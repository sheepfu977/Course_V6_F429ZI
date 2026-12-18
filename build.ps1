param([switch]$Flash)
$ErrorActionPreference = 'Stop'
$oldPath = $env:Path
$oldTemp = $env:TEMP
$oldTmp = $env:TMP
Push-Location $PSScriptRoot
try {
    $bin = Get-ChildItem "$HOME\Tools\GCC_ARM" -Recurse -Filter arm-none-eabi-gcc.exe -ErrorAction SilentlyContinue | Select-Object -First 1
    $env:Path = "$($bin.DirectoryName);$HOME\Tools\Make\bin;$HOME\Tools\OpenOCD\bin;$oldPath"
    $env:TEMP = $env:TMP = $PSScriptRoot
    if ($Flash) { make.exe flash } else { make.exe }
    if ($LASTEXITCODE) { throw "make failed ($LASTEXITCODE)" }
} finally {
    $env:Path = $oldPath
    $env:TEMP = $oldTemp
    $env:TMP = $oldTmp
    Pop-Location
}

