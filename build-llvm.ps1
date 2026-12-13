param(
    [string]$Compiler = 'i686-w64-mingw32-clang++',
    [string]$OutputDirectory = (Join-Path $PSScriptRoot 'build\llvm-win32')
)

$ErrorActionPreference = 'Stop'
$source = Join-Path $PSScriptRoot 'src'
$glut = Join-Path $PSScriptRoot 'vendor\glut'
$output = (New-Item -ItemType Directory -Force -Path $OutputDirectory).FullName
$commonFlags = @('-std=c++17', '-O2', '-DNDEBUG', '-Wall', '-Wextra', '-Wpedantic', '-Werror', '-static')
$geometry = @(
    (Join-Path $source 'Rasterizer.cpp'),
    (Join-Path $source 'CurveFitting.cpp')
)
$application = $geometry + @(
    (Join-Path $source 'Canvas.cpp'),
    (Join-Path $source 'MyCanvas.cpp'),
    (Join-Path $source 'main.cpp')
)

function Invoke-Compiler([string[]]$CompilerArguments) {
    & $Compiler @CompilerArguments
    if ($LASTEXITCODE -ne 0) {
        throw "Compiler exited with code $LASTEXITCODE."
    }
}

$graphics = @('-isystem', $glut, (Join-Path $glut 'glut32.lib'), '-lopengl32', '-lglu32', '-mwindows')
$targets = @(
    @{ Name = 'CircleRasterization'; Define = @('-DARTICULUS_RASTERIZATION') },
    @{ Name = 'BestFitCircle'; Define = @() }
)
foreach ($target in $targets) {
    $exe = Join-Path $output ($target.Name + '.exe')
    Invoke-Compiler ($commonFlags + $target.Define + $application + $graphics + @('-o', $exe))
}
Copy-Item -LiteralPath (Join-Path $glut 'glut32.dll') -Destination $output -Force

$testExe = Join-Path $output 'GeometryTests.exe'
$test = Join-Path $PSScriptRoot 'tests\GeometryTests.cpp'
Invoke-Compiler ($commonFlags + @('-I', $source) + $geometry + @($test, '-o', $testExe))
& $testExe
if ($LASTEXITCODE -ne 0) {
    throw "Geometry tests exited with code $LASTEXITCODE."
}
Write-Output "Executables: $output"
