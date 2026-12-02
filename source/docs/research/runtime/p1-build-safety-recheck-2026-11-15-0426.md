# P1 Linux build-safety recheck (15-nov-2026, 04:26 UTC)

## Read-only checks

- `/` is 100% full (0 bytes available) and 100% out of inodes.
- `/media/sda1` is 99% full, with 6.1 GiB available.
- `/var/lib/docker` is a separate NVMe filesystem, 95% full, with 24 GiB
  available and 6% inode use.
- `du -xhd1 /var/lib/docker` completes: 45 GiB total, including 44 GiB in
  `overlay2`, 694 MiB in containers, 384 MiB in volumes, 54 MiB in images and
  11 MiB in BuildKit. This does not reconcile the 433 GiB reported used by
  `df`; most filesystem use remains unexplained by the visible Docker tree.
- Host memory reports 7.2 GiB total, 3.7 GiB available and 1.1 GiB swap in use.
  Cgroup memory/CPU limit files were not readable in this session.
- `c++`, `g++`, `cmake`, `make` and `ninja` are not available on the host shell.
  Docker is installed, but `docker system df` did not return within 20 seconds.

## Decision

Do not build or create a builder/container yet. The Linux source build is still
blocked: there is no host compiler, the session-runtime root is full, project
storage has only 6.1 GiB free, and Docker's mount is 95% used. The read-only
Docker usage query timed out, and `du` does not explain most of the occupied
space reported by `df`. The existing 3 GiB compile/test container cap does not
establish safe image-build or host storage headroom.

No build, container, cleanup or host setting change was performed. Next
resource investigation: identify the unexplained filesystem usage and determine
a verified, resource-capped build route; do not delete user data to make room.

## Recipe

```sh
df -h / /media/sda1 /var/lib/docker
df -i / /media/sda1 /var/lib/docker
free -h
du -xhd1 /var/lib/docker
docker system df  # timed out at 20 seconds
```
