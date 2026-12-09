<#
Renders previews of every static mesh in the project (all of /Game) and builds contact sheets.

  powershell -ExecutionPolicy Bypass -File Scripts\Content\render_asset_previews.ps1          # only new meshes
  powershell -ExecutionPolicy Bypass -File Scripts\Content\render_asset_previews.ps1 -Force   # everything again
  ... -SheetsOnly    # rebuild the contact sheets from existing renders

Output (Saved/AssetPreviews):
  <Category>/<Asset>__<Mesh>.png   3/4 view + front view, grey 1.8 m figure for scale (meshes >= 50 cm)
  sheets/<Category>_NN.png         captioned contact sheets (name, size in cm, triangle count)
  index.json                       path, size, pivot, triangles, nanite, materials per mesh

Close the editor first: the script starts its own editor instance and quits it when done.
Alternative from an open editor: Tools > Execute Python Script... > render_asset_previews.py (it opens a temporary
level and leaves the editor open), then run this script with -SheetsOnly to join the views and build the sheets.
#>
param(
    [switch]$Force,
    [switch]$SheetsOnly,
    [string]$Root = "/Game",
    [string]$Engine = "C:\Program Files\Epic Games\UE_5.9"
)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

$Project = Resolve-Path (Join-Path $PSScriptRoot "..\..\PunchABunch.uproject")
$Out = Join-Path (Split-Path $Project) "Saved\AssetPreviews"

if (-not $SheetsOnly) {
    # The editor's -ExecutePythonScript cannot take a path with spaces: run a temp copy.
    $Py = Join-Path $env:TEMP "pab_render_asset_previews.py"
    Copy-Item (Join-Path $PSScriptRoot "render_asset_previews.py") $Py -Force
    $env:PAB_PREVIEW_FORCE = if ($Force) { "1" } else { "0" }
    $env:PAB_PREVIEW_ROOT = $Root
    $env:PAB_PREVIEW_QUIT = "1"   # this editor instance is ours: close it when done
    if ($Force -and (Test-Path $Out)) { Remove-Item (Join-Path $Out "*") -Recurse -Force }
    Write-Host "Rendering previews (editor runs minimized, quits by itself)..."
    # Not -ExecutePythonScript: that quits the editor as soon as the script returns, but the renderer keeps
    # working over many editor ticks and quits the editor itself when done. "py <file>" via -ExecCmds does not.
    $PyCmd = "py " + ($Py -replace '\\', '/')
    $EditorArgs = @("`"$Project`"", "-ExecCmds=`"$PyCmd`"", "-unattended", "-nosplash", "-nopause", "-NoLiveCoding", "-log=PABAssetPreviews.log")
    $LogPath = Join-Path (Split-Path $Project) "Saved\Logs\PABAssetPreviews.log"
    $Started = Get-Date
    $P = Start-Process -FilePath (Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor.exe") -ArgumentList $EditorArgs -WindowStyle Minimized -PassThru

    # Follow the editor log and echo the renderer's progress lines while it runs.
    $Reader = $null
    while (-not $P.HasExited) {
        if (-not $Reader -and (Test-Path $LogPath) -and (Get-Item $LogPath).LastWriteTime -ge $Started) {
            # (LastWriteTime, not CreationTime: Windows may carry over the old log's creation time.)
            $Stream = [IO.File]::Open($LogPath, 'Open', 'Read', 'ReadWrite, Delete')
            $Reader = New-Object IO.StreamReader($Stream)
        }
        if ($Reader) {
            while ($null -ne ($Line = $Reader.ReadLine())) {
                if ($Line -match 'PABPREVIEW (.*)') { Write-Host "  $($Matches[1])" }
            }
        }
        Start-Sleep -Milliseconds 500
    }
    if ($Reader) {
        while ($null -ne ($Line = $Reader.ReadLine())) {
            if ($Line -match 'PABPREVIEW (.*)') { Write-Host "  $($Matches[1])" }
        }
        $Reader.Dispose()
    }
    Write-Host "Editor exited with code $($P.ExitCode). Log: Saved\Logs\PABAssetPreviews.log"
}

# ------------------------------------------------------------------ join views, build sheets
$IndexPath = Join-Path $Out "index.json"
if (-not (Test-Path $IndexPath)) { throw "No index.json in $Out - did the render step fail? See Saved\Logs\PABAssetPreviews.log" }
$Index = Get-Content $IndexPath -Raw -Encoding UTF8 | ConvertFrom-Json   # PS 5.1 would read it as ANSI otherwise

$ViewsDir = Join-Path $Out "_views"
foreach ($e in $Index) {
    $Final = Join-Path $Out $e.preview
    $Base = [IO.Path]::GetFileNameWithoutExtension($Final)
    $V = @(0, 1) | ForEach-Object { Join-Path (Join-Path $ViewsDir (Split-Path (Split-Path $Final) -Leaf)) "${Base}__v$_.png" }
    if (-not ((Test-Path $V[0]) -and (Test-Path $V[1]))) { continue }
    $A = [Drawing.Image]::FromFile($V[0]); $B = [Drawing.Image]::FromFile($V[1])
    $Bmp = New-Object Drawing.Bitmap ($A.Width + $B.Width), $A.Height
    $G = [Drawing.Graphics]::FromImage($Bmp)
    $G.DrawImage($A, 0, 0, $A.Width, $A.Height); $G.DrawImage($B, $A.Width, 0, $B.Width, $B.Height)
    $G.Dispose(); $A.Dispose(); $B.Dispose()
    New-Item -ItemType Directory -Force (Split-Path $Final) | Out-Null
    $Bmp.Save($Final, [Drawing.Imaging.ImageFormat]::Png); $Bmp.Dispose()
    Remove-Item $V -Force
}

$SheetsDir = Join-Path $Out "sheets"
if (Test-Path $SheetsDir) { Remove-Item (Join-Path $SheetsDir "*") -Force }
New-Item -ItemType Directory -Force $SheetsDir | Out-Null
$Cols = 3; $Rows = 4; $CellW = 640; $CellH = 320; $CapH = 46
$Font = New-Object Drawing.Font "Segoe UI", 11, ([Drawing.FontStyle]::Bold), ([Drawing.GraphicsUnit]::Pixel)
$Small = New-Object Drawing.Font "Segoe UI", 11, ([Drawing.FontStyle]::Regular), ([Drawing.GraphicsUnit]::Pixel)
$Index | Group-Object category | ForEach-Object {
    $Items = @($_.Group | Sort-Object folder, mesh | Where-Object { Test-Path (Join-Path $Out $_.preview) })
    $PerSheet = $Cols * $Rows
    for ($s = 0; $s * $PerSheet -lt $Items.Count; $s++) {
        $Chunk = $Items[($s * $PerSheet)..([Math]::Min($Items.Count, ($s + 1) * $PerSheet) - 1)]
        $Bmp = New-Object Drawing.Bitmap ($Cols * $CellW), ([Math]::Ceiling($Chunk.Count / $Cols) * ($CellH + $CapH))
        $G = [Drawing.Graphics]::FromImage($Bmp)
        $G.Clear([Drawing.Color]::FromArgb(24, 24, 28))
        $G.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        for ($i = 0; $i -lt $Chunk.Count; $i++) {
            $e = $Chunk[$i]; $x = ($i % $Cols) * $CellW; $y = [Math]::Floor($i / $Cols) * ($CellH + $CapH)
            $Img = [Drawing.Image]::FromFile((Join-Path $Out $e.preview))
            $G.DrawImage($Img, $x, $y, $CellW, $CellH); $Img.Dispose()
            $Sz = "{0:0} x {1:0} x {2:0} cm" -f $e.size_cm[0], $e.size_cm[1], $e.size_cm[2]
            $G.DrawString("$($e.folder)", $Font, [Drawing.Brushes]::White, $x + 4, $y + $CellH + 3)
            $G.DrawString("$($e.mesh)   $Sz   $($e.triangles_lod0) tris", $Small, [Drawing.Brushes]::LightGray, $x + 4, $y + $CellH + 22)
        }
        $G.Dispose()
        $Bmp.Save((Join-Path $SheetsDir ("{0}_{1:00}.png" -f $_.Name, ($s + 1))), [Drawing.Imaging.ImageFormat]::Png); $Bmp.Dispose()
    }
}
Write-Host "Previews: $Out"
Write-Host "Sheets:   $SheetsDir"
