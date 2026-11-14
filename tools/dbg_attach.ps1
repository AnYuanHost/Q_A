# 轻量调试监视器：attach 到进程，记录首次异常（码/地址/线程）与退出码。
# 用法: powershell -ExecutionPolicy Bypass -File tools/dbg_attach.ps1 -Pid 1234 -Out D:\tmp\mon.log -Seconds 300
param(
    [int]$TargetPid,
    [string]$Out = 'mon.log',
    [int]$Seconds = 300
)
$src = @'
using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;

public static class DbgMon
{
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool DebugActiveProcess(uint pid);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool DebugActiveProcessStop(uint pid);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool WaitForDebugEvent(IntPtr ev, uint ms);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool ContinueDebugEvent(uint pid, uint tid, uint status);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool DebugSetProcessKillOnExit(bool kill);
    [DllImport("kernel32.dll")]
    static extern ulong GetTickCount64();

    const uint EXCEPTION_DEBUG_EVENT = 1;
    const uint EXIT_PROCESS_DEBUG_EVENT = 5;
    const uint DBG_CONTINUE = 0x00010002;
    const uint DBG_EXCEPTION_NOT_HANDLED = 0x80010001;

    public static string Run(uint pid, int seconds)
    {
        var sb = new StringBuilder();
        DebugSetProcessKillOnExit(false);
        if (!DebugActiveProcess(pid))
            return "attach failed err=" + Marshal.GetLastWin32Error();
        sb.AppendLine("attached pid=" + pid);
        IntPtr buf = Marshal.AllocHGlobal(1024);
        ulong deadline = GetTickCount64() + (ulong)seconds * 1000UL;
        int n = 0;
        while (GetTickCount64() < deadline)
        {
            for (int i = 0; i < 1024; i++) Marshal.WriteByte(buf, i, 0);
            if (!WaitForDebugEvent(buf, 500)) continue;
            uint code = (uint)Marshal.ReadInt32(buf, 0);
            uint tid = (uint)Marshal.ReadInt32(buf, 8);
            bool cont = true; uint status = DBG_CONTINUE;
            if (code == EXCEPTION_DEBUG_EVENT)
            {
                uint exc = (uint)Marshal.ReadInt32(buf, 16);
                ulong addr = (ulong)Marshal.ReadInt64(buf, 32);
                uint nparam = (uint)Marshal.ReadInt32(buf, 40);
                string extra = "";
                for (int k = 0; k < nparam && k < 3; k++)
                    extra += " p" + k + "=0x" + ((ulong)Marshal.ReadInt64(buf, 48 + 8 * k)).ToString("X");
                n++;
                sb.AppendLine(string.Format("[EXC] #{0} tid={1} code=0x{2:X8} addr=0x{3:X}{4}", n, tid, exc, addr, extra));
                // 首次异常一律继续（保持原生行为），让 WER/过滤器决定
                status = DBG_EXCEPTION_NOT_HANDLED;
            }
            else if (code == EXIT_PROCESS_DEBUG_EVENT)
            {
                uint ec = (uint)Marshal.ReadInt32(buf, 16);
                sb.AppendLine(string.Format("[EXIT] code={0} 0x{1:X8}", (int)ec, ec));
                ContinueDebugEvent(pid, tid, DBG_CONTINUE);
                break;
            }
            if (cont) ContinueDebugEvent(pid, tid, status);
        }
        Marshal.FreeHGlobal(buf);
        try { DebugActiveProcessStop(pid); } catch { }
        return sb.ToString();
    }
}
'@
Add-Type -TypeDefinition $src -Language CSharp
[DbgMon]::Run([uint32]$TargetPid, $Seconds) | Set-Content -Path $Out -Encoding UTF8
Write-Output ("monitor done -> " + $Out)
