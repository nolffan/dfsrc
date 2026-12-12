# The PowerShell of windows-install.bat (build/mkinstall.py puts it there,
# with the data after it). The same work as install.pl: see its header.
#
#   windows-install.bat [--accept-different] [--check] [source...]
#
# A source: a disc image (.iso .bin .img .mdf, or the .cue of a .bin), a
# mounted disc (its drive, e.g. E:\), an installed game directory, or a
# folder with disc images. Without sources: this folder and every CD/DVD
# or mounted drive.
$ErrorActionPreference = 'Stop'
$self = $args[0]
$here = Split-Path -Parent $self
Set-Location -LiteralPath $here
[Environment]::CurrentDirectory = $here
$accept = $false; $checkonly = $false
$sources = @()
foreach ($a in ($args | Select-Object -Skip 1)) {
    if ($a -eq '--accept-different') { $accept = $true }
    elseif ($a -eq '--check') { $checkonly = $true }
    elseif ($a -like '--*') { Write-Host "unknown option $a"; exit 2 }
    else { $sources += $a }
}

# --- the data (after the marker) ---------------------------------------------
$disc = @{}; $src = @{}; $files = @(); $variant = ''
$cur = $null; $on = $false
foreach ($l in [IO.File]::ReadAllLines($self)) {
    if (-not $on) { if ($l -eq ('__DFSRC_' + 'INSTALL_DATA__')) { $on = $true }; continue }
    if ($l -match '^D (\S+) (\d+) (\S+)\t(.*)$') {
        $disc[$Matches[1]] = @{ id = $Matches[1]; blocks = [int64]$Matches[2]; label = $Matches[3]; name = $Matches[4] }
    } elseif ($l -match '^S (\d+) (\S+) (\d+) (\d+)\t(.*)$') {
        $src[[int]$Matches[1]] = @{ id = $Matches[2]; off = [int64]$Matches[3]; size = [int64]$Matches[4]; path = $Matches[5] }
    } elseif ($l -match '^F (\d+) ([0-9a-f]{64}) (copy|is) (req|opt)\t([^\t]+)\t(.*)$') {
        $cur = @{ size = [int64]$Matches[1]; sha = $Matches[2]; kind = $Matches[3]; need = $Matches[4];
                  dest = $Matches[5]; names = $Matches[6].Split('|'); ranges = New-Object System.Collections.ArrayList }
        $files += $cur
    } elseif ($l -match '^R (\S+) (\d+) (\d+) (\d+) (\d+)$') {
        [void]$cur.ranges.Add(@($Matches[1], [int64]$Matches[2], [int64]$Matches[3], [int]$Matches[4], [int64]$Matches[5]))
    } elseif ($l -match '^V (\S+)$') { $variant = $Matches[1] }
    elseif ($l -eq 'E' -or $l -eq 'DFSRCINSTALL 1') { }
    else { Write-Host "The data at the end of this script is damaged: $l"; exit 1 }
}
if ($files.Count -eq 0) { Write-Host 'No data at the end of this script.'; exit 1 }
if (-not (Test-Path -LiteralPath (Join-Path $here 'dfbhd.exe')) -or -not (Test-Path -LiteralPath (Join-Path $here 'SHA256SUMS'))) {
    Write-Host "$here is not the unpacked archive (no dfbhd.exe or SHA256SUMS)."; exit 1
}

function Sha-Stream($stream, [int64]$limit) {
    $h = [Security.Cryptography.SHA256]::Create()
    $buf = New-Object byte[] 1048576
    $left = $limit
    while ($true) {
        $want = $buf.Length
        if ($limit -ge 0) { if ($left -le 0) { break }; if ($left -lt $want) { $want = [int]$left } }
        $n = $stream.Read($buf, 0, $want)
        if ($n -le 0) { break }
        [void]$h.TransformBlock($buf, 0, $n, $null, 0)
        $left -= $n
    }
    [void]$h.TransformFinalBlock($buf, 0, 0)
    return ([BitConverter]::ToString($h.Hash) -replace '-', '').ToLower()
}
function Sha-File($path) {
    $s = [IO.File]::OpenRead($path)
    try { return Sha-Stream $s -1 } finally { $s.Close() }
}
function Test-Correct($f) {
    $p = Join-Path $here $f.dest
    if (-not (Test-Path -LiteralPath $p -PathType Leaf)) { return $false }
    if ((Get-Item -LiteralPath $p).Length -ne $f.size) { return $false }
    return (Sha-File $p) -eq $f.sha
}

if ($checkonly) {
    $bad = 0
    foreach ($f in $files) {
        if (Test-Correct $f) { continue }
        if ($f.need -eq 'opt' -and -not (Test-Path -LiteralPath (Join-Path $here $f.dest))) { continue }
        Write-Host "   not correct: $($f.dest)"; $bad++
    }
    if ($bad) { Write-Host "$bad files are missing or not correct"; exit 1 }
    Write-Host 'every file is correct'; exit 0
}

# --- reading the sources -----------------------------------------------------
# Windows paths do not care about case: a path joins as it is.
function Find-Path($base, $rel) {
    $p = $base
    foreach ($c in $rel.Split('/')) {
        if ($c -eq '' -or $c -eq '.') { continue }
        if ($c -eq '..') { $p = Split-Path -Parent $p; continue }
        $p = Join-Path $p $c
    }
    if (Test-Path -LiteralPath $p) { return $p }
    return $null
}

function Open-Image($path) {
    $data = $path
    if ($path -match '\.cue$') {
        $text = [IO.File]::ReadAllText($path)
        if ($text -notmatch '(?mi)^\s*FILE\s+"([^"]+)"') { return $null }
        $bin = $Matches[1]
        if ($text -notmatch '(?i)TRACK\s+0?1\s+MODE1/(2352|2048)') { return $null }
        $data = Join-Path (Split-Path -Parent $path) $bin
        if (-not (Test-Path -LiteralPath $data)) { return $null }
    }
    $fs = [IO.File]::Open($data, 'Open', 'Read', 'Read')
    $head = New-Object byte[] 16
    $n = $fs.Read($head, 0, 16)
    $img = @{ path = $path; fs = $fs; sector = 2048; skip = 0 }
    $sync = ($n -eq 16) -and ($head[0] -eq 0) -and ($head[11] -eq 0)
    for ($i = 1; $i -le 10; $i++) { if ($head[$i] -ne 255) { $sync = $false } }
    if ($sync) {
        if ($fs.Length % 2352 -eq 0) { $img.sector = 2352 } elseif ($fs.Length % 2448 -eq 0) { $img.sector = 2448 } else { $img.sector = 2352 }
        if ($head[15] -eq 2) { $img.skip = 24 } else { $img.skip = 16 }
    }
    return $img
}

# (image, offset, length) -> bytes of the user data, or $null
function Read-Image($img, [int64]$off, [int]$n) {
    $out = New-Object byte[] $n
    $fs = $img.fs
    if ($img.sector -eq 2048) {
        [void]$fs.Seek($off, 'Begin')
        $got = 0
        while ($got -lt $n) { $r = $fs.Read($out, $got, $n - $got); if ($r -le 0) { return $null }; $got += $r }
        return ,$out
    }
    $pos = 0
    while ($pos -lt $n) {
        $sec = [Math]::Floor($off / 2048)
        $in = [int]($off % 2048)
        $take = 2048 - $in
        if ($n - $pos -lt $take) { $take = $n - $pos }
        [void]$fs.Seek([int64]$sec * $img.sector + $img.skip + $in, 'Begin')
        $got = 0
        while ($got -lt $take) { $r = $fs.Read($out, $pos + $got, $take - $got); if ($r -le 0) { return $null }; $got += $r }
        $pos += $take; $off += $take
    }
    return ,$out
}

function Get-Volume($img) {
    $pvd = Read-Image $img (16 * 2048) 2048
    if ($null -eq $pvd) { return $null }
    if ($pvd[0] -ne 1 -or [Text.Encoding]::ASCII.GetString($pvd, 1, 5) -ne 'CD001') { return $null }
    $label = [Text.Encoding]::ASCII.GetString($pvd, 40, 32).TrimEnd()
    return @($label, [BitConverter]::ToUInt32($pvd, 80))
}

$used = @{}
foreach ($f in $files) { foreach ($r in $f.ranges) { $used[$r[3]] = $true } }
$image = @{}; $mounted = @{}; $gamedirs = @()

function Add-Image($p) {
    try { $img = Open-Image $p } catch { $img = $null }
    if ($null -eq $img) { Write-Host "   ${p}: not read"; return }
    $v = Get-Volume $img
    if ($null -eq $v) { Write-Host "   ${p}: not a disc image"; $img.fs.Close(); return }
    foreach ($d in $disc.Values) {
        if ($v[0] -eq $d.label -and [int64]$v[1] -eq $d.blocks) {
            if (-not $image.ContainsKey($d.id)) { $script:image[$d.id] = $img; Write-Host "   ${p}: $($d.name)" }
            return
        }
    }
    Write-Host "   ${p}: not a disc of this release ($($v[0]), $($v[1]) blocks)"
    $img.fs.Close()
}

function Add-Dir($dir, $quiet) {
    $any = $false
    foreach ($d in $disc.Values) {
        if ($mounted.ContainsKey($d.id)) { continue }
        $paths = @{}; $ok = $true
        foreach ($k in $used.Keys) {
            if ($src[$k].id -ne $d.id) { continue }
            $p = Find-Path $dir $src[$k].path
            if ($null -eq $p) { $ok = $false; break }
            $paths[$k] = $p
        }
        if ($ok -and $paths.Count -gt 0) { $script:mounted[$d.id] = $paths; Write-Host "   ${dir}: $($d.name) (mounted)"; $any = $true }
    }
    if ($dir.TrimEnd('\') -ne $here.TrimEnd('\') -and (Find-Path $dir 'resource.pff')) {
        $script:gamedirs += $dir; Write-Host "   ${dir}: an installed game directory"; $any = $true
    }
    $imgs = @(Get-ChildItem -LiteralPath $dir -File -ErrorAction SilentlyContinue |
              Where-Object { $_.Extension -match '^\.(iso|cue|bin|img|mdf)$' -and ($_.Extension -eq '.cue' -or $_.Length -gt 1048576) } |
              Sort-Object Name)
    $cued = @{}
    foreach ($i in $imgs) { if ($i.Extension -eq '.cue') { $cued[$i.BaseName.ToLower()] = $true } }
    foreach ($i in $imgs) {
        if ($i.Extension -eq '.bin' -and $cued.ContainsKey($i.BaseName.ToLower())) { continue }
        Add-Image $i.FullName; $any = $true
    }
    if (-not $any -and -not $quiet) { Write-Host "   ${dir}: no disc, disc image or game found" }
}

Write-Host '== looking for your copy of the game'
if ($sources.Count -gt 0) {
    foreach ($a in $sources) {
        if (Test-Path -LiteralPath $a -PathType Container) { Add-Dir (Resolve-Path -LiteralPath $a).ProviderPath $false }
        elseif (Test-Path -LiteralPath $a -PathType Leaf) {
            if ($a -match '\.(7z|zip|rar)$') { Write-Host "   ${a}: unpack it first (it holds the disc image)" }
            else { Add-Image (Resolve-Path -LiteralPath $a).ProviderPath }
        } else { Write-Host "   ${a}: not found" }
    }
} else {
    Add-Dir $here $true
    foreach ($drv in [IO.DriveInfo]::GetDrives()) {
        if ($drv.DriveType -eq 'CDRom' -and $drv.IsReady) { Add-Dir $drv.RootDirectory.FullName $true }
    }
}

# --- writing the files -------------------------------------------------------
$buf = New-Object byte[] 1048576

# The bytes of a file from a disc (image or mounted): each piece to $sink.
function Get-DiscBytes($f, $sink) {
    foreach ($r in $f.ranges) {
        $id = $r[0]; $off = $r[1]; $n = $r[2]; $k = $r[3]; $foff = $r[4]
        $fs = $null
        if (-not $image.ContainsKey($id)) { $fs = [IO.File]::Open($mounted[$id][$k], 'Open', 'Read', 'Read') }
        try {
            while ($n -gt 0) {
                $take = [int][Math]::Min($n, 1048576)
                if ($image.ContainsKey($id)) {
                    $b = Read-Image $image[$id] $off $take
                    if ($null -eq $b) { return $false }
                } else {
                    $b = New-Object byte[] $take
                    [void]$fs.Seek($foff, 'Begin')
                    $got = 0
                    while ($got -lt $take) { $x = $fs.Read($b, $got, $take - $got); if ($x -le 0) { return $false }; $got += $x }
                }
                & $sink $b
                $off += $take; $foff += $take; $n -= $take
            }
        } finally { if ($fs) { $fs.Close() } }
    }
    return $true
}

function Write-From($f, $how, $path) {
    $dest = Join-Path $here $f.dest
    $part = "$dest.part"
    $dd = Split-Path -Parent $dest
    if (-not (Test-Path -LiteralPath $dd)) { [void](New-Item -ItemType Directory -Path $dd) }
    $out = [IO.File]::Create($part)
    $h = [Security.Cryptography.SHA256]::Create()
    $state = @{ size = [int64]0; pending = (New-Object IO.MemoryStream); bad = $false }
    $write = { param($b) $out.Write($b, 0, $b.Length); [void]$h.TransformBlock($b, 0, $b.Length, $null, 0); $state.size += $b.Length }
    $ok = $true; $different = $false
    try {
        if ($how -eq 'disc') {
            if ($f.kind -eq 'is') {
                # chunks: a 16-bit length and a raw deflate stream
                $inflate = {
                    param($b)
                    $p = $state.pending
                    $p.Write($b, 0, $b.Length)
                    $all = $p.ToArray(); $pos = 0
                    while ($all.Length - $pos -ge 2) {
                        $n = [int]$all[$pos] + 256 * [int]$all[$pos + 1]
                        if ($all.Length - $pos -lt 2 + $n) { break }
                        $ms = [IO.MemoryStream]::new($all, $pos + 2, $n)
                        $z = New-Object IO.Compression.DeflateStream($ms, [IO.Compression.CompressionMode]::Decompress)
                        $o = New-Object IO.MemoryStream
                        $z.CopyTo($o); $z.Close()
                        & $write ($o.ToArray())
                        $pos += 2 + $n
                    }
                    $rest = New-Object IO.MemoryStream
                    $rest.Write($all, $pos, $all.Length - $pos)
                    $state.pending = $rest
                }
                $ok = Get-DiscBytes $f $inflate
                if ($state.pending.Length -ne 0) { $ok = $false }
            } else {
                $ok = Get-DiscBytes $f $write
            }
        } else {
            # an installed game: the file by its name (its first bytes: a
            # mounted disc gives the movies a false, larger size)
            $in = [IO.File]::OpenRead($path)
            try {
                $left = $f.size
                while ($left -gt 0) {
                    $n = $in.Read($buf, 0, [int][Math]::Min($left, $buf.Length))
                    if ($n -le 0) { break }
                    $b = New-Object byte[] $n; [Array]::Copy($buf, $b, $n)
                    & $write $b; $left -= $n
                }
                if ($accept -and $in.Length -gt $f.size) {
                    $different = $true
                    while (($n = $in.Read($buf, 0, $buf.Length)) -gt 0) {
                        $b = New-Object byte[] $n; [Array]::Copy($buf, $b, $n); & $write $b
                    }
                }
            } finally { $in.Close() }
        }
    } catch { $ok = $false } finally { $out.Close() }
    [void]$h.TransformFinalBlock($buf, 0, 0)
    $sha = ([BitConverter]::ToString($h.Hash) -replace '-', '').ToLower()
    if ($ok -and $state.size -eq $f.size -and $sha -eq $f.sha) {
        if (Test-Path -LiteralPath $dest) { Remove-Item -LiteralPath $dest -Force }
        Move-Item -LiteralPath $part -Destination $dest; return 1
    }
    if ($how -eq 'dir' -and $accept -and $state.size -ge $f.size) {
        if (Test-Path -LiteralPath $dest) { Remove-Item -LiteralPath $dest -Force }
        Move-Item -LiteralPath $part -Destination $dest
        Write-Host "   warning: $($f.dest) is not the file of the US discs (--accept-different)"
        return 2
    }
    Remove-Item -LiteralPath $part -Force
    return 0
}

Write-Host "== writing the files into $here"
$written = 0; $kept = 0; $diff = 0; $missing = @(); $optional = @()
$ordered = $files | Sort-Object @{ Expression = { $_.ranges[0][0] } }, @{ Expression = { $_.ranges[0][1] } }
foreach ($f in $ordered) {
    if (Test-Correct $f) { $kept++; continue }
    $id = $f.ranges[0][0]
    $done = 0
    if ($image.ContainsKey($id) -or $mounted.ContainsKey($id)) {
        $done = Write-From $f 'disc' $null
        if (-not $done) { Write-Host "   $($f.dest): not correct on the disc ($($disc[$id].name)): the disc or image is damaged" }
    }
    if (-not $done) {
        foreach ($g in $gamedirs) {
            foreach ($n in $f.names) {
                $p = Find-Path $g $n
                if ($null -eq $p -or -not (Test-Path -LiteralPath $p -PathType Leaf)) { continue }
                $done = Write-From $f 'dir' $p
                if ($done) { break }
                Write-Host "   ${p}: not the file of the US discs"
            }
            if ($done) { break }
        }
    }
    if ($done) { $written++; if ($done -eq 2) { $diff++ }; Write-Host "   $($f.dest)" }
    elseif ($f.need -eq 'opt') { $optional += $f.dest }
    else { $missing += $f.dest }
}
foreach ($img in $image.Values) { $img.fs.Close() }

Write-Host "   $written files written, $kept already correct"
if ($optional.Count) { Write-Host "   not found: $($optional -join ' ')"; Write-Host '   (the movies; the game plays without them)' }
if ($missing.Count) {
    Write-Host ''
    Write-Host 'error: these files are missing:'
    foreach ($m in $missing) { Write-Host "   $m" }
    Write-Host 'Give the two discs (or their images) of Delta Force: Black Hawk Down (USA)'
    Write-Host 'and Team Sabre (USA), or a game directory with both installed.'
    Write-Host 'See INSTALL.md.'
    exit 1
}
Write-Host ''
Write-Host "The game is installed in $here."
if ($diff) { Write-Host 'Some files are not those of the US discs: the game can fail.' }
if ($variant -eq 'legacy') {
    Write-Host 'This is a legacy build (the retail game): it needs the Black Hawk Down disc'
    Write-Host 'in a drive, and the letter of that drive in assets.cd (for example D:).'
}
Write-Host 'Start dfbhd.exe.'
exit 0
