# Dot-source this file to put the Visual Studio 2022 tools (cl, cmake, ninja, clang-tidy) on PATH.
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$visualStudio = & $vswhere -version '[17,18)' -latest -property installationPath
if (-not $visualStudio) { throw 'Visual Studio 2022 with the C++ workload is required.' }

# VsDevCmd.bat expects to find vswhere.exe on PATH.
$env:PATH = "$(Split-Path $vswhere);$env:PATH"

if ($env:VSCMD_VER -notlike '17.*') {
    $devCmd = Join-Path $visualStudio 'Common7\Tools\VsDevCmd.bat'
    cmd /c "`"$devCmd`" -arch=x64 -host_arch=x64 -no_logo && set" | ForEach-Object {
        $name, $value = $_ -split '=', 2
        if ($value) { Set-Item "env:$name" $value }
    }
}

$env:VCPKG_ROOT = Join-Path $visualStudio 'VC\vcpkg'
$cmakeTools = Join-Path $visualStudio 'Common7\IDE\CommonExtensions\Microsoft\CMake'
$env:PATH = @(
    (Join-Path $visualStudio 'VC\Tools\Llvm\x64\bin'),
    (Join-Path $cmakeTools 'CMake\bin'),
    (Join-Path $cmakeTools 'Ninja'),
    $env:PATH) -join ';'
