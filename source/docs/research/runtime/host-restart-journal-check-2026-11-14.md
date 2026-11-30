# Host restart: bounded journal check (14-nov-2026)

## Direct evidence

`journalctl --list-boots` showed the previous boot ending at 21:28 UTC and the current boot starting at 21:29 UTC. At 21:29:21 UTC, the current boot's kernel log reported:

```text
x86/amd: Previous system reset reason [0x02000800]: hardware watchdog timer expired
```

A bounded search of the previous boot's kernel journal returned no OOM kill, thermal trip/critical-temperature, or kernel-panic entry. Its last 80 kernel records end with routine Docker network-interface teardown/setup messages around 21:27 UTC. This absence is not proof that no earlier fault occurred; the previous boot ended abruptly and logs may not contain the cause.

## Interpretation and limits

The firmware reset-reason register reports a **hardware watchdog expiration** for the reboot. It does not identify why the watchdog expired. This evidence neither confirms nor excludes overheating, memory pressure, a stalled CPU, firmware behavior, or a software deadlock. The `thermal_sys` and `NMI watchdog` messages seen at boot are initialization messages, not thermal-trip or OOM evidence.

## Related systemd warning

The previous-boot journal also logged `/etc/systemd/system.conf.d/59-runtime-watchdog.conf:3: Assignment outside of section. Ignoring.` Read-only inspection found the file contains `RuntimeWatchdogSec=45s` but no `[Manager]` section. Systemd therefore ignored that setting. This configuration error may be relevant to watchdog handling, but it does not prove the cause of the recorded expiration. No system configuration was changed.

## Active watchdog path observed after restart

`systemctl show` reported `RuntimeWatchdogUSec=0`; a separate `zima-watchdog.service` was active with `Restart=always` and runs `/DATA/zima-logger/watchdog-keeper.sh`. `lsof` showed the feeder shell and its `sleep` child holding `/dev/watchdog`. The script attempts to set a 45 s hardware timeout and feeds every 8 s, but `watchdog.log` at 21:29:24 says the timeout change failed and remained 60 s. The live device read showed `state=active`, `timeout=60`, `timeleft=56`, `nowayout=0`.

This confirms the dedicated feeder and hardware watchdog were active after the reboot; the reset record is consistent with that watchdog firing if feeds stop. It still does not establish why feeding stopped or link the event to a particular workload. Do not simply enable PID1's ignored watchdog setting while the separate feeder is active; coordinating a second watchdog client could alter reset behavior.

## Prior-boot feeder journal

`journalctl -b -1 -u zima-watchdog.service --no-pager -o short-iso -n 40` returned only the service start and the 15:55:34 UTC permission-denied write to `/sys/class/watchdog/watchdog0/timeout`. It contained no service stop/restart record before the reset. The feeder script does not log each successful 8-second write, so these records cannot establish whether its feed loop kept running until the kernel stopped responding.

## Feeder service behavior

Read-only `systemctl cat` showed `Type=simple`, `Restart=always`,
`RestartSec=3`, `KillSignal=SIGTERM`, `TimeoutStopSec=10`, and `Nice=-5`.
The script feeds by writing `1` every 8 seconds, logs a fatal error if a feed
write fails, and traps TERM/INT to send the magic `V` before closing the device.
It does not log each successful feed. The unit comment still claims a 45-second
hardware timeout, although the live device reported 60 seconds. These settings
describe intended recovery behavior; they do not show whether the feeder loop
stopped before the reset or establish the reset's underlying cause.

No diagnostic stress test, build, container, or device-setting change was performed for this check. Keep resource-heavy work paused; the available evidence supports recording a watchdog reset, not assigning a root cause.
