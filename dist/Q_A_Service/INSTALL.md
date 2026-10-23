# Q_A Service Package - Install & Run

## 1. Requirements
- Windows 10/11 x64
- Node.js >= v18 (frontend server only; verified on v24)
- Nothing else - kernel service is a native exe

## 2. Quick start
Double-click `scripts\start-all.cmd`:
- starts the kernel service window (Service_Base.exe --daemon)
- starts the web server window (node server\server.js, KERNEL_MODE=service)
- opens the browser at the actual bound port (auto-scans 3789..3809 if busy)

Manual: `scripts\start-kernel.cmd` then `scripts\start-web.cmd`.

Verify: Inspect page footer shows kernel data source (inspect.snapshot),
or `curl http://localhost:<port>/api/v1/status` -> "kernelAlive": true.

## 3. Stop
`scripts\stop-kernel.cmd` for the kernel; close the node window for the web.

## 4. Layout
  x64\Release\Service_Base.exe   kernel service (--daemon; no args = self-test)
  x64\Debug\*.dll                kernel plugin libraries
  KRS\                           knowledge base data (KRS_Base / Service_KRS / Data\KRS_Solution)
  KRS\Service_Exchange\          frontend<->kernel exchange dir (requests/ responses/)
  webapp\app\                    frontend server + pages (pure Node, no npm deps)
  scripts\                       start/stop scripts (ASCII, codepage-safe)

## 5. Protocol
Frontend<->kernel communicate via KRS\Service_Exchange\ file exchange;
see repo .devin/skills/kernel-service-protocol/SKILL.md.
Ops: service.ping / service.echo / service.shutdown / inspect.snapshot

## 6. Troubleshooting
- Page OFFLINE/static snapshot: kernel not running; start-kernel window
  must print "ServiceDaemon listening".
- Port busy: set PORT=3790 before start-web.cmd, browse localhost:3790.
- Port busy: server auto-scans 3789..3809; PORT env forces a specific port.
