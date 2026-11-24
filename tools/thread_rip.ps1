# 取指定进程所有线程的 RIP，并按 .map 反查符号（无调试器时的挂起定位工具）
# 用法: powershell -File tools/thread_rip.ps1 -Exe Service_Base -Map Service_Base/x64/Release/Service_Base.map
param(
    [int]$ProcId = 0,
    [string]$Exe = 'Service_Base',
    [string]$Map = 'Service_Base/x64/Release/Service_Base.map'
)

$src = @'
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Runtime.InteropServices;

public static class ThreadRip
{
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern IntPtr OpenThread(uint access, bool inherit, uint tid);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern uint SuspendThread(IntPtr h);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern uint ResumeThread(IntPtr h);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool CloseHandle(IntPtr h);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool GetThreadContext(IntPtr h, IntPtr ctx);

    const uint THREAD_SUSPEND_RESUME = 0x0002;
    const uint THREAD_GET_CONTEXT = 0x0008;
    const uint THREAD_QUERY_INFORMATION = 0x0040;
    const uint CONTEXT_CONTROL = 0x00100001;

    public static List<string> Dump(int pid, string mapPath)
    {
        var outp = new List<string>();
        var p = Process.GetProcessById(pid);
        ulong modBase = 0; ulong modEnd = 0; string modName = "";
        foreach (ProcessModule m in p.Modules)
        {
            if (m.ModuleName.Equals("Service_Base.exe", StringComparison.OrdinalIgnoreCase))
            {
                modBase = (ulong)m.BaseAddress.ToInt64();
                modEnd = modBase + (ulong)m.ModuleMemorySize;
                modName = m.FileName;
            }
        }
        outp.Add(string.Format("pid={0} base=0x{1:X} size=0x{2:X} {3}", pid, modBase, modEnd - modBase, modName));

        // parse map
        var syms = new List<KeyValuePair<ulong, string>>();
        ulong prefBase = 0;
        if (File.Exists(mapPath))
        {
            foreach (var line in File.ReadLines(mapPath))
            {
                var t = line.Trim();
                int sp = t.IndexOf(' ');
                if (sp <= 8) continue;
                string a = t.Substring(0, sp);
                ulong addr;
                if (!ulong.TryParse(a, System.Globalization.NumberStyles.HexNumber, null, out addr)) continue;
                if (a.Length == 16 && prefBase == 0) prefBase = addr & 0xFFFFFFFFFFFF0000UL;
                int colon = t.IndexOf(':');
                string rest = colon > 0 ? t.Substring(colon + 1).Trim() : t.Substring(sp).Trim();
                if (rest.Length == 0) continue;
                syms.Add(new KeyValuePair<ulong, string>(addr, rest));
            }
            syms.Sort((x, y) => x.Key.CompareTo(y.Key));
        }
        outp.Add("map symbols=" + syms.Count + " prefBaseGuess=0x" + prefBase.ToString("X"));

        foreach (ProcessThread th in p.Threads)
        {
            string name = "";
            try { name = th.ThreadState + "/" + th.WaitReason; } catch { }
            IntPtr h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, false, (uint)th.Id);
            if (h == IntPtr.Zero)
            {
                outp.Add(string.Format("tid={0} open-fail err={1} state={2}", th.Id, Marshal.GetLastWin32Error(), name));
                continue;
            }
            try
            {
                SuspendThread(h);
                IntPtr buf = Marshal.AllocHGlobal(1232);
                for (int i = 0; i < 1232; i++) Marshal.WriteByte(buf, i, 0);
                Marshal.WriteInt32(buf, 0x30, unchecked((int)CONTEXT_CONTROL));
                ulong rip = 0, rsp = 0;
                if (GetThreadContext(h, buf))
                {
                    rip = (ulong)Marshal.ReadInt64(buf, 0xF8);
                    rsp = (ulong)Marshal.ReadInt64(buf, 0x98);
                }
                Marshal.FreeHGlobal(buf);
                string sym = "?";
                if (rip >= modBase && rip < modEnd && syms.Count > 0)
                {
                    ulong rva = rip - modBase;
                    ulong want = prefBase + rva;
                    int lo = 0, hi = syms.Count - 1, best = -1;
                    while (lo <= hi)
                    {
                        int mid = (lo + hi) / 2;
                        if (syms[mid].Key <= want) { best = mid; lo = mid + 1; }
                        else hi = mid - 1;
                    }
                    if (best >= 0) sym = syms[best].Value + "+0x" + (want - syms[best].Key).ToString("X");
                }
                else if (rip == 0) sym = "(no-context)";
                else sym = "(outside module)";
                outp.Add(string.Format("tid={0} rip=0x{1:X} rsp=0x{2:X} {3} state={4}", th.Id, rip, rsp, sym, name));
            }
            finally
            {
                ResumeThread(h);
                CloseHandle(h);
            }
        }
        return outp;
    }
}
'@
Add-Type -TypeDefinition $src -Language CSharp
if ($ProcId -ne 0) { $p = Get-Process -Id $ProcId -ErrorAction SilentlyContinue } else { $p = @(Get-Process $Exe -ErrorAction SilentlyContinue)[0] }
if (-not $p) { Write-Output "process not running"; exit 1 }
[ThreadRip]::Dump($p.Id, (Resolve-Path $Map).Path) | ForEach-Object { Write-Output $_ }
