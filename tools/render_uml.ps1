# Renders every docs/uml/*.puml to PNG and SVG.
# Needs Java, plantuml.jar and Graphviz (dot). Paths can be overridden:
#   .\tools\render_uml.ps1 -PlantUml C:\tools\plantuml.jar -Dot "C:\Program Files\Graphviz\bin\dot.exe"
param(
    [string]$PlantUml = "$PSScriptRoot\..\..\tools_ext\plantuml.jar",
    [string]$Dot = "$PSScriptRoot\..\..\tools_ext\graphviz\Graphviz-12.2.1-win64\bin\dot.exe"
)
$ErrorActionPreference = "Stop"
$env:GRAPHVIZ_DOT = (Resolve-Path $Dot).Path
$jar = (Resolve-Path $PlantUml).Path
Push-Location "$PSScriptRoot\..\docs\uml"
try {
    foreach ($fmt in "png", "svg") {
        java "-DPLANTUML_LIMIT_SIZE=12000" -jar $jar "-t$fmt" -charset UTF-8 *.puml
        if ($LASTEXITCODE -ne 0) { throw "PlantUML failed ($fmt)" }
    }
} finally {
    Pop-Location
}
