param(
    [string] $CompilerPath,
    [string] $OutputDirectory
)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path

if (-not $CompilerPath) {
    $compiler = Get-Command ISCC.exe -CommandType Application -ErrorAction SilentlyContinue
    $candidates = @(
        $compiler.Source
        "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
        "$env:ProgramFiles\Inno Setup 7\ISCC.exe"
        "${env:ProgramFiles(x86)}\Inno Setup 7\ISCC.exe"
        "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe"
        "$env:LOCALAPPDATA\Programs\Inno Setup 7\ISCC.exe"
    )
    $CompilerPath = $candidates | Where-Object { $_ -and (Test-Path -LiteralPath $_ -PathType Leaf) } |
        Select-Object -First 1
}
if (-not $CompilerPath -or -not (Test-Path -LiteralPath $CompilerPath -PathType Leaf)) {
    throw 'Inno Setup compiler not found. Install Inno Setup 6.3 or later, or pass -CompilerPath.'
}

$profile = Get-Content -LiteralPath (Join-Path $root 'runtime/compatibility/lightburn_profile.h') -Raw
$version = [regex]::Match($profile, 'packageVersion\[\]\s*=\s*"(?<value>\d+\.\d+\.\d+)"').Groups['value'].Value
$bridge = [regex]::Match($profile, 'bridgeName\[\]\s*=\s*L"(?<value>native_bridge_v\d+\.dll)"').Groups['value'].Value
if (-not $version -or -not $bridge) {
    throw 'Could not read the addon version and bridge filename from lightburn_profile.h.'
}

if (-not $OutputDirectory) {
    $OutputDirectory = Join-Path $root 'dist'
}
$OutputDirectory = [IO.Path]::GetFullPath($OutputDirectory)
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
$script = Join-Path $PSScriptRoot 'LightBurnAddons.iss'
& $CompilerPath "/DRuntimeVersion=$version" "/DBridgeFile=$bridge" "/O$OutputDirectory" $script
if ($LASTEXITCODE -ne 0) {
    throw "Installer compilation failed with exit code $LASTEXITCODE. Run build.cmd first."
}
