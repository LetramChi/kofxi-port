# P2 build-resource recheck (15-nov-2026, 00:33 UTC)

## Findings

Read-only checks at 00:33 UTC report:

```text
/dev/root       1.5G total, 1.5G used, 0 available, 100% used
/dev/sda1       458G total, 452G used, 6.3G available, 99% used (/media/sda1, project)
/dev/nvme0n1p8  457G total, 448G used, 8.9G available, 99% used (/var/lib/docker)
```

The root filesystem has no free inodes. `/media/sda1` has 29 million free inodes (2% used); `/var/lib/docker` has 28 million free inodes (5% used). The shell has no `c++`, `g++`, `clang++`, CMake, Make or Ninja; Docker is present at `/usr/bin/docker`.

Since the 23:39 UTC reading on 14-nov, reported free space on the Docker mount fell from 11 GiB to 8.9 GiB and utilization rose from 98% to 99%; the cause is unknown. Project-mount free space remained 6.3 GiB. Docker image/cache usage was not queried and remains unknown. The current Arcade session inventory still contains only `r01-manual-20261109-02`, a converted source-format-v1 recording without the original settings provenance, Mac event log or state-hash stream. The host restart cause remains unverified.

## Safety decision

No build, container launch, Docker usage query, submodule fetch, cleanup or benchmark was attempted. Keep Flycast build work deferred: `/` is full, both large mounts are nearly full, Docker cache usage is unknown, and no native compiler/build toolchain is installed. Do not remove existing caches or user data to create headroom. These readings do not diagnose RAM or temperature.

## Evidence and limits

- Read-only commands: `date -Is`, `df -h / /media/sda1 /var/lib/docker`, `df -i / /media/sda1 /var/lib/docker`, and `command -v` checks for `c++`, `g++`, `clang++`, `cmake`, `make`, `ninja`, and `docker`.
- Read-only inventory: `artifacts/arcade-runs/` and `artifacts/arcade-runs/r01-manual-20261109-02/`.
- No Docker daemon query or workload was started; Docker cache size remains unknown.
