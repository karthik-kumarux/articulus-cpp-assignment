param([string]$Zig = 'zig')

$ErrorActionPreference = 'Stop'
$source = Join-Path $PSScriptRoot 'src'
$output = Join-Path $PSScriptRoot 'demo\geometry.wasm'
$inputs = @('Rasterizer.cpp', 'CurveFitting.cpp', 'GeometryWasm.cpp') | ForEach-Object {
    Join-Path $source $_
}

& $Zig c++ -target wasm32-wasi -mexec-model=reactor -std=c++17 -O2 -DNDEBUG -fno-exceptions `
    -Wall -Wextra -Werror '-Wl,--strip-all' '-Wl,--export=grid_buffer' '-Wl,--export=shape_buffer' `
    '-Wl,--export=rasterize_grid' '-Wl,--export=fit_grid' @inputs -o $output
if ($LASTEXITCODE -ne 0) {
    throw "WebAssembly build failed with exit code $LASTEXITCODE."
}
Write-Output "WebAssembly module: $output"
