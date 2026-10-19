# Q_A MCP 一键安装脚本
# 用法：右键"使用 PowerShell 运行"，或在 PowerShell 中执行 .\install.ps1
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$OutputEncoding = New-Object System.Text.UTF8Encoding($false)

$PkgDir  = Split-Path -Parent $MyInvocation.MyCommand.Path
$Exe     = Join-Path $PkgDir 'x64\Release\Q_A_MCP.exe'
$Config  = Join-Path $PkgDir 'mcp_config.json'

Write-Host ''
Write-Host '==========================================' -ForegroundColor Cyan
Write-Host '  Q_A MCP Server 一键安装' -ForegroundColor Cyan
Write-Host '==========================================' -ForegroundColor Cyan
Write-Host "  包目录 : $PkgDir"
Write-Host ''

# ---------- 1. 检查主程序 ----------
if (-not (Test-Path $Exe)) {
    Write-Host "[错误] 未找到主程序：$Exe" -ForegroundColor Red
    Write-Host '       请保持 x64\Release\Q_A_MCP.exe 的目录结构不变。' -ForegroundColor Red
    exit 1
}
Write-Host "[1/3] 已找到 Q_A_MCP.exe" -ForegroundColor Green

# ---------- 2. 生成绝对路径配置 ----------
# JSON 中反斜杠需转义为双反斜杠
$escaped = $Exe.Replace('\', '\\')
$json = @"
{
  "mcpServers": {
    "q_a": {
      "command": "$escaped",
      "args": []
    }
  }
}
"@
$Utf8NoBom = New-Object System.Text.UTF8Encoding($false)
[System.IO.File]::WriteAllText($Config, $json, $Utf8NoBom)
Write-Host "[2/3] 已生成 mcp_config.json（绝对路径）" -ForegroundColor Green

# ---------- 3. 连通性验证 ----------
Write-Host '[3/3] 运行连通性测试...' -ForegroundColor Cyan
$request = '{"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"name":"mcp_echo","arguments":{"text":"install-ok"}}}'
$out = $request | & $Exe 2>&1
Write-Host "      输出：$out"
if ($out -match 'install-ok') {
    Write-Host '[完成] MCP 服务端运行正常！' -ForegroundColor Green
} else {
    Write-Host '[警告] 未收到预期回显，请检查输出。' -ForegroundColor Yellow
}

Write-Host ''
Write-Host '------------------------------------------' -ForegroundColor Cyan
Write-Host '  生成的 mcp_config.json 内容：' -ForegroundColor Cyan
Write-Host '------------------------------------------' -ForegroundColor Cyan
Get-Content $Config
Write-Host '------------------------------------------' -ForegroundColor Cyan
Write-Host ''
Write-Host '请把上面的 q_a 配置合并进你的 MCP 客户端（如 Devin）的 mcpServers 中。' -ForegroundColor Yellow
Write-Host ''