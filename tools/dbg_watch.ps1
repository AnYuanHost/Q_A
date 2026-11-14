# 启动沙盒 daemon 并守护：进程退出时把退出码写入 exit_code.txt（0xC00000FD=栈溢出, 0xC0000409=fastfail, 0xC0000005=AV）
param(
    [string]$Dir = 'D:\AGI\Q_A\AI0001\Q_A\前端网页\app\data\sandbox\dbg\x64\Release',
    [switch]$NoDiag,
    [string]$CodeFile = 'D:\AGI\Q_A\AI0001\Q_A\前端网页\app\data\sandbox\dbg\x64\Release\exit_code.txt'
)
Get-Process Service_Base -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 800
foreach ($f in @('daemon_err.log','daemon_out.log','svc_engine_crash.log','svc_attach_trace.log','exit_code.txt')) {
    Remove-Item (Join-Path $Dir $f) -ErrorAction SilentlyContinue
}
if ($NoDiag) { Remove-Item Env:\QA_DIAG -ErrorAction SilentlyContinue } else { $env:QA_DIAG = '1' }
$p = Start-Process -FilePath (Join-Path $Dir 'Service_Base.exe') `
    -ArgumentList '--sandbox','--daemon' `
    -WorkingDirectory $Dir -WindowStyle Hidden -PassThru `
    -RedirectStandardOutput (Join-Path $Dir 'daemon_out.log') `
    -RedirectStandardError (Join-Path $Dir 'daemon_err.log')
Set-Content -Path (Join-Path $Dir 'pid.txt') -Value $p.Id
$p.WaitForExit()
$code = '0x{0:X8}' -f $p.ExitCode
Set-Content -Path $CodeFile -Value ("exit=" + $p.ExitCode + " " + $code)
