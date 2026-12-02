# P2 build-resource recheck (14-nov-2026, 23:39 UTC)

## Findings

A read-only storage/toolchain check at 23:39 UTC reported three distinct filesystems:

```text
/dev/root       1.5G total, 1.5G used, 0 available, 100% used
/dev/sda1       458G total, 452G used, 6.3G available, 99% used (/media/sda1, project)
/dev/nvme0n1p8  457G total, 447G used, 11G available, 98% used (/var/lib/docker)
```

`/` also had no free inodes. `/media/sda1` had 29 million free inodes (2% used); `/var/lib/docker` had 28 million free inodes (5% used). The host shell has no `cmake` or `c++`. A read-only status check at 23:33 UTC found the pinned Flycast checkout at detached HEAD `d5e74ad`, with no source modifications.

The earlier report's 11 GiB free reading was for the separate Docker data mount; that mount still reports 11 GiB free. The project mount has 6.3 GiB free. Docker image/cache usage was not queried and remains unknown. The host restart cause remains unverified; these storage readings do not establish RAM or thermal causation.

## Safety decision

No build, container launch, submodule fetch, cleanup, or benchmark was attempted. Do not start the Flycast/recomp build or create a BuildKit builder in this state. The existing one-job and container memory caps do not solve the full root filesystem or the nearly full project and Docker mounts. Recheck Docker usage and establish disk headroom before any image/build work. Preserve existing build and cache data until its ownership and contents are understood.

## Evidence and limits

- Read-only commands: `date -Is`, `df -h / /media/sda1 /var/lib/docker`, `df -i / /media/sda1 /var/lib/docker`, `command -v cmake`, `command -v c++`, `readlink -f /var/lib/docker`, and `git -C build/flycast-p2-source status --short --branch`.
- No memory, temperature, watchdog, or Docker-cache diagnosis was performed in this recheck.
