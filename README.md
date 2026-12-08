# City Manager

A Linux command-line suite for managing infrastructure problem reports across city districts. Written in C using POSIX system calls directly, with no external libraries.

## Components

| Directory | Purpose |
|---|---|
| `city_manager/` | Main CLI: create districts, add/list/view/filter/remove reports |
| `city_hub/` | Interactive shell that starts the monitor and runs scorers |
| `monitor_reports/` | Background process that receives a signal each time a report is added |
| `scorer/` | Computes each inspector's workload score for a district |

## Features
- Role-based access (`manager`, `inspector`) enforced via Unix permission bits
- Per-district binary storage of reports (`reports.dat`) and configurable severity threshold (`district.cfg`)
- Audit log of every action (`logged_district`)
- Symlink `active_reports-<district>` pointing to each district's reports
- Report filtering with conditions (`field:operator:value`)
- Real-time monitor notification via `SIGUSR1`
- Single-instance monitor guaranteed through a PID file (`.monitor_pid`)
- Workload scoring: sum of report severities per inspector, one `scorer` process per district, results returned through pipes

## Architecture

```
city_manager --add ──kill(SIGUSR1)──► monitor_reports
                                          ▲ stdout (pipe)
city_hub ── fork/exec ── hub_mon ─────────┘
   │
   └── fork/exec + pipe ──► scorer <district> ◄── reads city_manager/data/<district>/reports.dat
```

## Build
```bash
make
```

## Usage

### city_manager
Run from inside `city_manager/`:
```
./city_manager --role <manager|inspector> --user <name> --<command> <district_id> [args]
```

| Command | Role | Description |
|---|---|---|
| `--add_district <district>` | manager | Create a district (folder, reports file, config, log, symlink) |
| `--add <district> <id> <lat> <lon> <category> <severity> <description>` | manager, inspector | Add a report |
| `--list <district>` | manager, inspector | Show file info and list all reports |
| `--view <district> <id>` | manager, inspector | Show full details of one report |
| `--remove_report <district> <id>` | manager | Delete a report |
| `--update_threshold <district> <1-3>` | manager | Set the severity threshold |
| `--filter <district> <cond>...` | manager, inspector | Show reports matching all conditions |
| `--remove_district <district>` | manager | Delete a district and its symlink |

**Filter conditions:** `field:operator:value`
- Fields: `severity`, `category`, `inspector`, `timestamp`
- Operators: `==`, `!=`, `>`, `<`, `>=`, `<=` (`category` and `inspector` only support `==` and `!=`)
- Quote conditions containing `>` or `<`, e.g. `"severity:>=:2"`, so the shell doesn't treat them as redirects.

### city_hub
Run from inside `city_hub/`:
```bash
./city_hub
city_hub> start_monitor
city_hub> calculate_scores downtown uptown
```

| Hub command | Description |
|---|---|
| `start_monitor` | Starts the monitor in the background; its output is shown prefixed with `[MONITOR]:` |
| `calculate_scores <d1> [d2 ...]` | Runs the scorer for each district and prints inspector workload scores |

To stop the monitor: `kill -INT $(cat .monitor_pid)` (from the project root).

### Example session
Terminal 1:
```bash
cd city_hub && ./city_hub
city_hub> start_monitor
```
Terminal 2:
```bash
cd city_manager
./city_manager --role manager --user alice --add_district downtown
./city_manager --role inspector --user bob --add downtown 1 44.43 26.10 pothole 2 "Large pothole on main road"
./city_manager --role manager --user alice --filter downtown "severity:>=:2" category:==pothole
```
Terminal 1 now shows `[MONITOR]: Received SIGUSR1: new report added`. Then:
```
city_hub> calculate_scores downtown
District downtown
Inspector bob: workload score=2
```

## Concepts demonstrated
File I/O (`open/read/write/lseek/ftruncate`), file metadata and permissions (`stat`, `chmod`), symlinks, process creation (`fork`, `execl`, `wait`), pipes (`pipe`, `dup2`), signals (`sigaction`, `kill`, `SIGUSR1`, `SIGINT`), async-signal-safe handlers, Makefiles.

## Limitations
- Roles are provided on the command line, so this simulates access control rather than providing real authentication.
- Programs use relative paths and must be run from their own directory.
- Reports are stored as raw binary structs, so data files are not portable across architectures.