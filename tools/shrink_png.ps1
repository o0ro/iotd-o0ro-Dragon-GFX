# shrink_png.ps1 - Dragon GFX: make screenshots smaller without any quality loss (for uploads, e.g. GitHub)
# The mod saves PNGs uncompressed. This script re-saves them with PNG compression (deflate, lossless)
# and checks pixel by pixel that the result is identical. Originals are never changed, only moved.
#
# Usage:  shrink_png.ps1                    -> all PNGs in ..\screenshots
#         shrink_png.ps1 a.png b.png folder -> these files / folders
#         or drag & drop files/folders onto shrink_png.bat
# Output: subfolder "small" next to each file (same file name). After a successful check the original
#         is moved to the subfolder "original", so the next run does not process it again.
#         Files inside "small" or "original" are never touched.
param([Parameter(ValueFromRemainingArguments = $true)][string[]]$Paths)

Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'

if (-not $Paths -or $Paths.Count -eq 0) { $Paths = @(Join-Path $PSScriptRoot '..\screenshots') }

# collect PNG files (folders: only the folder itself, not the "small" subfolder)
$files = foreach ($p in $Paths) {
    if (Test-Path -LiteralPath $p -PathType Container) { Get-ChildItem -LiteralPath $p -Filter *.png -File }
    elseif (Test-Path -LiteralPath $p -PathType Leaf) { Get-Item -LiteralPath $p }
    else { Write-Warning "Not found: $p" }
}
$files = @($files | Where-Object { $_.Extension -ieq '.png' -and $_.Directory.Name -notin @('small', 'original') })
if ($files.Count -eq 0) { Write-Host 'No PNG files found.'; return }

# raw 32-bit pixel data of a bitmap (for the lossless check)
function Get-Pixels([System.Drawing.Bitmap]$bmp) {
    $r = New-Object System.Drawing.Rectangle 0, 0, $bmp.Width, $bmp.Height
    $d = $bmp.LockBits($r, [System.Drawing.Imaging.ImageLockMode]::ReadOnly, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    try {
        $buf = New-Object byte[] ($d.Stride * $bmp.Height)
        [System.Runtime.InteropServices.Marshal]::Copy($d.Scan0, $buf, 0, $buf.Length)
        return ,$buf
    } finally { $bmp.UnlockBits($d) }
}

$sumIn = 0; $sumOut = 0; $ok = 0; $bad = 0
# free file name in a folder (name, name_2, name_3 ...)
function Get-FreeName([string]$dir, [string]$name) {
    $p = Join-Path $dir $name; $n = 2
    while (Test-Path -LiteralPath $p) { $p = Join-Path $dir ("{0}_{1}{2}" -f [IO.Path]::GetFileNameWithoutExtension($name), $n, [IO.Path]::GetExtension($name)); $n++ }
    return $p
}

foreach ($f in $files) {
    $outDir = Join-Path $f.DirectoryName 'small'
    $origDir = Join-Path $f.DirectoryName 'original'
    foreach ($d in $outDir, $origDir) { if (-not (Test-Path -LiteralPath $d)) { New-Item -ItemType Directory -Path $d | Out-Null } }
    $out = Get-FreeName $outDir $f.Name
    $src = $null; $chk = $null
    try {
        # load via a stream copy so the original file is not kept locked
        $bytes = [System.IO.File]::ReadAllBytes($f.FullName)
        $ms = New-Object System.IO.MemoryStream (, $bytes)
        $src = New-Object System.Drawing.Bitmap $ms
        # 24 bit RGB is enough for screenshots (no transparency) and keeps the file small
        $rgb = $src.Clone((New-Object System.Drawing.Rectangle 0, 0, $src.Width, $src.Height), [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
        $rgb.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
        $rgb.Dispose()

        # lossless check: compare all pixels of original and result
        $chk = New-Object System.Drawing.Bitmap $out
        $same = $chk.Width -eq $src.Width -and $chk.Height -eq $src.Height -and
                [System.Linq.Enumerable]::SequenceEqual([byte[]](Get-Pixels $src), [byte[]](Get-Pixels $chk))
        $chk.Dispose(); $chk = $null

        $in = $f.Length; $new = (Get-Item -LiteralPath $out).Length
        if ($same) {
            $ok++; $sumIn += $in; $sumOut += $new
            $src.Dispose(); $src = $null
            Move-Item -LiteralPath $f.FullName -Destination (Get-FreeName $origDir $f.Name)   # done -> not processed again
            Write-Host ("{0}: {1:N1} MB -> {2:N1} MB ({3:N0} %)" -f $f.Name, ($in / 1MB), ($new / 1MB), (100 * $new / $in))
        } else {
            $bad++; Remove-Item -LiteralPath $out
            Write-Warning "$($f.Name): result differs from the original - not saved"
        }
    } catch {
        $bad++; Write-Warning "$($f.Name): $($_.Exception.Message)"
    } finally {
        if ($chk) { $chk.Dispose() }
        if ($src) { $src.Dispose() }
    }
}
if ($ok) { Write-Host ("`n{0} file(s): {1:N1} MB -> {2:N1} MB, pixels identical. Small files: subfolder 'small', originals moved to 'original'." -f $ok, ($sumIn / 1MB), ($sumOut / 1MB)) }
if ($bad) { Write-Host "$bad file(s) failed." }
