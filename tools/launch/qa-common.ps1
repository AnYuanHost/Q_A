# qa-common.ps1 - shared helpers for the Q_A launch scripts.
# ASCII only on purpose: these files are copied verbatim into the package and
# every previous attempt at CJK text here ended up as '?' garbage (the packer
# used Out-File -Encoding ascii).
$ErrorActionPreference = 'Continue'

# Resolve the install root by probing upwards: dev tree = repo root,
# package = the dir holding scripts\.
function Find-QARoot {
    $d = $PSScriptRoot
    for ($i = 0; $i -lt 4 -and $d; $i++) {
        if ((Test-Path (Join-Path $d 'KRS')) -and
            (Test-Path (Join-Path $d 'x64\Release\Service_Base.exe'))) {
            return [System.IO.Path]::GetFullPath($d)
        }
        $d = Split-Path -Parent $d
    }
    throw "[qa] cannot locate Q_A root (need KRS\ + x64\Release\Service_Base.exe above $PSScriptRoot)"
}

function Get-QAConfig {
    $root = Find-QARoot
    $web = Join-Path $root 'webapp\app'
    if (-not (Test-Path (Join-Path $web 'server\server.js'))) {
        $alt = Join-Path $root 'frontend\app'
        if (Test-Path (Join-Path $alt 'server\server.js')) { $web = $alt }
    }
    if (-not (Test-Path (Join-Path $web 'server\server.js'))) {
        $alt = Join-Path $root ([string]([char]0x524D) + [string]([char]0x7AEF) + [string]([char]0x7F51) + [string]([char]0x9875) + '\app')
        if (Test-Path (Join-Path $alt 'server\server.js')) { $web = $alt }
    }
    if (-not (Test-Path (Join-Path $web 'server\server.js'))) {
        throw "[qa] cannot locate the frontend app dir (webapp\app or the dev tree) under $root"
    }
    return [pscustomobject]@{
        Root     = $root
        Kernel   = Join-Path $root 'x64\Release\Service_Base.exe'
        WebDir   = [System.IO.Path]::GetFullPath($web)
        Exchange = Join-Path $root 'KRS\Service_Exchange'
        PortFile = Join-Path $web 'data\server-port.txt'
        PidFile  = Join-Path $web 'data\server-pid.txt'
        Launch   = $PSScriptRoot
    }
}

function Get-QAPortRange { return @(3789, 3809) }

# Fast listener scan over the Q_A port range (netstat parses in <1s;
# Get-NetTCPConnection snapshots the whole system table and takes seconds).
function Get-QAListeners {
    $r = Get-QAPortRange
    netstat -ano 2>$null | ForEach-Object {
        if ($_ -match '\s+TCP\s+\S+:(\d+)\s+\S+\s+LISTENING\s+(\d+)\s*$') {
            $pt = [int]$Matches[1]
            if ($pt -ge $r[0] -and $pt -le $r[1]) {
                [pscustomobject]@{ Port = $pt; Pid = [int]$Matches[2] }
            }
        }
    }
}

function Test-QAPortListening([int]$Port) {
    if (-not $Port) { return $false }
    return [bool](Get-QAListeners | Where-Object { $_.Port -eq $Port } | Select-Object -First 1)
}

function Get-QAProcInfo([int]$procId) {
    try {
        $c = Get-CimInstance Win32_Process -Filter "ProcessId=$procId" -ErrorAction SilentlyContinue
        if (-not $c) { return '' }
        $owner = ''
        try { $owner = (Invoke-CimMethod -InputObject $c -MethodName GetOwner -ErrorAction SilentlyContinue).User } catch { }
        return " name=$($c.Name) ppid=$($c.ParentProcessId) owner=$owner"
    } catch { return '' }
}

# Kill one pid and PROVE it died. Stop-Process alone fails silently on
# detached / foreign-session / suspended processes, which is what produced the
# endless "could not kill" warnings.
function Stop-QAProcess([int]$procId, [string]$why, [switch]$Quiet) {
    if (-not $procId) { return $true }
    if (-not (Get-Process -Id $procId -ErrorAction SilentlyContinue)) { return $true }
    Stop-Process -Id $procId -Force -ErrorAction SilentlyContinue
    Start-Sleep -Milliseconds 250
    if (Get-Process -Id $procId -ErrorAction SilentlyContinue) {
        & taskkill /F /T /PID $procId 2>&1 | Out-Null
        Start-Sleep -Milliseconds 250
    }
    if (Get-Process -Id $procId -ErrorAction SilentlyContinue) {
        try {
            $w = Get-CimInstance Win32_Process -Filter "ProcessId=$procId" -ErrorAction SilentlyContinue
            if ($w) {
                Invoke-CimMethod -InputObject $w -MethodName Terminate -Arguments @{ Reason = 0 } -ErrorAction SilentlyContinue | Out-Null
            }
        } catch { }
        Start-Sleep -Milliseconds 400
    }
    if (Get-Process -Id $procId -ErrorAction SilentlyContinue) {
        if (-not $Quiet) {
            Write-Host ("[stop] WARNING: could not kill pid $procId ($why)" + (Get-QAProcInfo $procId))
        }
        return $false
    }
    if (-not $Quiet) { Write-Host "[stop] killed $why pid $procId" }
    return $true
}

# The web server's sandbox keepalive respawns Service_Base every ~10s, so a
# one-shot kill is not enough: sweep until the process set stays empty for a
# full quiet window, then decide.
function Stop-QAKernel([int]$DeadlineSec = 12, [switch]$Quiet) {
    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    $quietSince = $null
    while ($sw.Elapsed.TotalSeconds -lt $DeadlineSec) {
        $alive = @(Get-Process -Name Service_Base -ErrorAction SilentlyContinue)
        if ($alive.Count -eq 0) {
            if ($null -eq $quietSince) { $quietSince = $sw.Elapsed.TotalSeconds }
            # two full seconds with nothing alive = no keepalive respawn pending
            if (($sw.Elapsed.TotalSeconds - $quietSince) -ge 2.0) { return $true }
            Start-Sleep -Milliseconds 250
            continue
        }
        $quietSince = $null
        foreach ($p in $alive) { Stop-QAProcess ([int]$p.Id) 'kernel daemon' -Quiet:$Quiet | Out-Null }
        Start-Sleep -Milliseconds 400
    }
    return ((@(Get-Process -Name Service_Base -ErrorAction SilentlyContinue)).Count -eq 0)
}

# Web servers can be started by our scripts, by npm/pm2, or by hand; match on
# cmdline first, then on "still listening on the Q_A port range".
function Stop-QAWebServers([string]$WebDir, [switch]$Quiet) {
    $killed = 0
    $serverSeen = $false
    if ($WebDir) {
        $pf = Join-Path $WebDir 'data\server-pid.txt'
        if (Test-Path $pf) {
            $wpid = 0
            try { $wpid = [int](([System.IO.File]::ReadAllText($pf)).Trim()) } catch { $wpid = 0 }
            if ($wpid) {
                $p = Get-Process -Id $wpid -ErrorAction SilentlyContinue
                if ($p -and $p.ProcessName -eq 'node') {
                    $serverSeen = $true
                    if (Stop-QAProcess $wpid 'web server' -Quiet:$Quiet) { $killed++ }
                }
            }
            try { [System.IO.File]::Delete($pf) } catch { }
        }
    }
    $listenerPids = @()
    try { $listenerPids = @(Get-QAListeners | ForEach-Object { $_.Pid } | Sort-Object -Unique) } catch { }
    try {
        Get-CimInstance Win32_Process -Filter "Name='node.exe'" -ErrorAction SilentlyContinue |
            Where-Object {
                if ($_.ProcessId -eq $PID) { return $false }
                $cl = [string]$_.CommandLine
                if ($cl -match 'server[\\/]server\.js') { return $true }
                if ($cl -match '(^|[\s"])server\.js(\s|"|$)') {
                    return ($listenerPids -contains [int]$_.ProcessId)
                }
                return $false
            } |
            ForEach-Object {
                $serverSeen = $true
                if (Stop-QAProcess ([int]$_.ProcessId) 'stray web server' -Quiet:$Quiet) { $killed++ }
            }
    } catch { }
    # Leftover "cmd /k start-*.cmd" host windows lock x64\Release / webapp.
    try {
        Get-CimInstance Win32_Process -Filter "Name='cmd.exe'" -ErrorAction SilentlyContinue |
            Where-Object {
                $_.CommandLine -match 'start-kernel\.cmd|start-web\.cmd|start-kernel\.ps1|start-web\.ps1'
            } |
            ForEach-Object { Stop-QAProcess ([int]$_.ProcessId) 'start window' -Quiet:$Quiet | Out-Null }
    } catch { }
    # Universal catch: anything still LISTENING on the Q_A range.
    try {
        Get-QAListeners | ForEach-Object { $_.Pid } | Sort-Object -Unique | ForEach-Object {
            $serverSeen = $true
            if (Stop-QAProcess ([int]$_) 'listener on Q_A port' -Quiet:$Quiet) { $killed++ }
        }
    } catch { }
    return [pscustomobject]@{ Killed = $killed; ServerSeen = $serverSeen }
}

function Get-QAPortFromFiles {
    param($Cfg)
    if ($Cfg.PortFile -and (Test-Path $Cfg.PortFile)) {
        try {
            $v = [int](([System.IO.File]::ReadAllText($Cfg.PortFile)).Trim())
            if ($v -gt 0) { return $v }
        } catch { }
    }
    return 0
}

# End-to-end connectivity: HTTP -> server -> Service_Exchange -> kernel.
# /api/v1/health only proves the HTTP server answers. It is /api/v1/status that
# carries a real service.ping round trip (kernelAlive), so that is the gate.
function Invoke-QAHttpGet([string]$Url, [int]$TimeoutSec = 8) {
    # HttpWebRequest with Proxy=$null on purpose: Invoke-WebRequest / curl honour
    # HTTP(S)_PROXY and the system proxy, and a local proxy on localhost:7450
    # answers 404 for /api/v1/* - which then looks like "the server is broken".
    $req = $null
    try {
        $req = [System.Net.HttpWebRequest]::Create($Url)
        $req.Proxy = $null
        $req.Timeout = $TimeoutSec * 1000
        $req.ReadWriteTimeout = $TimeoutSec * 1000
        $req.CachePolicy = New-Object System.Net.Cache.RequestCachePolicy 'NoCacheNoStore'
        $resp = $req.GetResponse()
        $sr = New-Object System.IO.StreamReader($resp.GetResponseStream(), [System.Text.Encoding]::UTF8)
        $text = $sr.ReadToEnd()
        $sr.Close()
        $code = [int]$resp.StatusCode
        $resp.Close()
        $body = $null
        try { $body = $text | ConvertFrom-Json } catch { }
        return [pscustomobject]@{ Ok = ($code -ge 200 -and $code -lt 300); Status = $code; Body = $body; Raw = $text; Error = '' }
    } catch {
        $code = 0
        try { $code = [int]$_.Exception.Response.StatusCode } catch { }
        if ($req) { try { $req.Abort() } catch { } }
        return [pscustomobject]@{ Ok = $false; Status = $code; Body = $null; Raw = ''; Error = "$($_.Exception.Message)" }
    }
}

# The API wraps every payload as { ok, data }. Unwrap without caring which
# shape we got, so the checks below read .mode / .kernelAlive either way.
function Get-QAData($Body) {
    if ($null -eq $Body) { return $null }
    if ($Body.PSObject.Properties.Name -contains 'data') { return $Body.data }
    return $Body
}

# Exchange owner: the daemon publishes <pid>, <exe full path>, <sandbox flag> into
# KRS\Service_Exchange\owner.txt at startup. The single-instance mutex only
# guarantees "one daemon per exchange dir" -- it cannot tell WHICH tree owns it.
# Without this check a foreign kernel (dev tree, stale instance, copied KRS) can
# hold the exchange while this tree's daemon exits silently, yet verify-conn still
# passes because it only enumerates processes named Service_Base.exe. That is the
# "hijack" symptom: page answers hang while a kernel window looks healthy.
function Get-QAExchangeOwner {
    param([Parameter(Mandatory=$true)]$Cfg)
    $f = Join-Path $Cfg.Exchange 'owner.txt'
    if (-not (Test-Path -LiteralPath $f)) { return $null }
    $lines = @(Get-Content -LiteralPath $f -ErrorAction SilentlyContinue)
    if ($lines.Count -lt 2) { return $null }
    $pidNum = 0
    if (-not [int]::TryParse($lines[0].Trim(), [ref]$pidNum)) { return $null }
    return [pscustomobject]@{
        Pid = $pidNum
        Exe = $lines[1].Trim()
        Sandbox = ($lines.Count -ge 3 -and $lines[2].Trim() -eq '1')
    }
}

# Owner must be alive AND be this tree's kernel; otherwise requests go elsewhere.
function Test-QAExchangeOwner {
    param([Parameter(Mandatory=$true)]$Cfg)
    $o = Get-QAExchangeOwner -Cfg $Cfg
    if ($null -eq $o) { return [pscustomobject]@{ Ok = $true; Reason = ''; Owner = $null } }
    $proc = Get-Process -Id $o.Pid -ErrorAction SilentlyContinue
    if ($null -eq $proc) {
        return [pscustomobject]@{ Ok = $false; Owner = $o
            Reason = ("exchange owner.txt points to pid={0} which is not alive (stale owner)" -f $o.Pid) }
    }
    $want = [System.IO.Path]::GetFullPath($Cfg.Kernel)
    $got = [System.IO.Path]::GetFullPath($o.Exe)
    if ($o.Sandbox) {
        return [pscustomobject]@{ Ok = $false; Owner = $o
            Reason = ("exchange is owned by a SANDBOX daemon pid={0} ({1}); run scripts\stop-all.cmd" -f $o.Pid, $got) }
    }
    if ($got -ne $want) {
        return [pscustomobject]@{ Ok = $false; Owner = $o
            Reason = ("exchange hijacked by foreign kernel pid={0}: {1} (this tree expects {2})" -f $o.Pid, $got, $want) }
    }
    return [pscustomobject]@{ Ok = $true; Reason = ''; Owner = $o }
}

function Test-QAConnection {
    param(
        [int]$Port = 0,
        [int]$TimeoutSec = 60,
        [switch]$Quiet
    )
    $cfg = Get-QAConfig
    if (-not $Port) { $Port = Get-QAPortFromFiles $cfg }
    if (-not $Port) { $Port = 3789 }

    $Say = {
        param([string]$m)
        if (-not $Quiet) { Write-Host "[verify] $m" }
    }

    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    $health = $null; $status = $null
    $lastWhy = ''
    while ($sw.Elapsed.TotalSeconds -lt $TimeoutSec) {
        if (-not (Test-QAPortListening $Port)) {
            $lastWhy = "no listener on port $Port"
            Start-Sleep -Milliseconds 500
            continue
        }
        $health = Invoke-QAHttpGet "http://127.0.0.1:$Port/api/v1/health" 8
        if (-not $health.Ok) {
            $lastWhy = "GET /api/v1/health -> $($health.Status) $($health.Error)"
            Start-Sleep -Milliseconds 700
            continue
        }
        $hd = Get-QAData $health.Body
        if ($null -eq $hd) {
            $lastWhy = 'GET /api/v1/health returned no JSON (is another program on this port?)'
            Start-Sleep -Milliseconds 700
            continue
        }
        $status = Invoke-QAHttpGet "http://127.0.0.1:$Port/api/v1/status" 15
        if ($status.Ok) {
            $sd = Get-QAData $status.Body
            if ($null -ne $sd -and [bool]$sd.kernelAlive) { break }
            $reply = ''
            if ($null -ne $sd) { $reply = [string]$sd.kernelReply }
            $lastWhy = "kernelAlive=false ($reply)"
            & $Say $lastWhy
        } else {
            $lastWhy = "GET /api/v1/status -> $($status.Status) $($status.Error)"
            & $Say $lastWhy
        }
        Start-Sleep -Milliseconds 800
    }

    $result = [pscustomobject]@{
        Pass = $false; Port = $Port; Mode = ''; KernelAlive = $false
        Reply = ''; ElapsedSec = [math]::Round($sw.Elapsed.TotalSeconds, 1)
        KernelPid = 0; System = ''; Reason = ''
    }

    $hs = if ($health -and $health.Ok) { Get-QAData $health.Body } else { $null }
    $ss = if ($status -and $status.Ok) { Get-QAData $status.Body } else { $null }

    if (-not (Test-QAPortListening $Port)) {
        $result.Reason = "no listener on port $Port"
    } elseif ($null -eq $hs) {
        $result.Reason = "GET /api/v1/health failed ($lastWhy)"
    } elseif ($null -eq $ss) {
        $result.Reason = "GET /api/v1/status failed ($lastWhy)"
    } else {
        $result.Mode = [string]$hs.mode
        $result.System = [string]$ss.system
        $result.KernelAlive = [bool]$ss.kernelAlive
        $result.Reply = [string]$ss.kernelReply
        $kp = @(Get-Process -Name Service_Base -ErrorAction SilentlyContinue)
        if ($kp.Count -gt 0) { $result.KernelPid = [int]$kp[0].Id }
        if ($result.Mode -ne 'service') {
            $result.Reason = "server mode is '$($result.Mode)', expected 'service' (KERNEL_MODE not set?)"
        } elseif ($result.System -notlike '*Q_A*') {
            # identity check: a foreign listener on the same port can also answer 200
            $result.Reason = "listener on $Port is not a Q_A server (system='$($result.System)')"
        } elseif (-not $result.KernelAlive) {
            $result.Reason = "kernelAlive=false ($($result.Reply))"
        } elseif (-not $result.KernelPid) {
            $result.Reason = 'Service_Base.exe is not running'
        } else {
            $own = Test-QAExchangeOwner -Cfg $cfg
            if ($null -ne $own.Owner) { $result.KernelPid = [int]$own.Owner.Pid }
            if (-not $own.Ok) {
                $result.Reason = $own.Reason
            } else {
                $result.Pass = $true
            }
        }
    }
    return $result
}
