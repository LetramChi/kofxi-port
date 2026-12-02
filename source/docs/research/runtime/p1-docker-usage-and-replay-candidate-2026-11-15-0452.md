# P1 Docker storage interpretation and Linux replay candidate (15-nov-2026)

> **Follow-up correction (15-nov):** the Docker-preset replay in this report
> also ran without the AW ROM. The runner did not export
> `KOFXI_DECRYPTED_DIR`; its `scene=0` and 58 unmapped MMIO accesses are not
> valid game-vs-platform evidence. See the [corrected replay report](p1-rom-path-fix-cross-platform-replay-2026-11-15.md).

## Docker filesystem accounting

The 433–437 GiB shown as used by `df /var/lib/docker` is **not Docker-only
usage**. `findmnt` reports `/var/lib/docker` as ext4 device `259:8`
(`/dev/nvme0n1p8`) mounted at filesystem root `/.docker`. The same ext4 device
is mounted at `/DATA` and `/var/lib/casaos_data`, and its subdirectories are
mounted at `/media`, `/opt`, `/var/log` and other host service paths. `df`
reports use for the whole shared ext4 volume, not for the `/.docker` subtree.
The previous 388 GiB difference between `df` and a walk of `/var/lib/docker`
was therefore mischaracterized as unexplained Docker usage; do not clean
Docker based on that comparison.

Read-only directory accounting finds 45 GiB in `/var/lib/docker` with default
hard-link handling (52 GiB when counting links; 44 GiB apparent size). This is
an estimate of the visible Docker subtree, not Docker's reclaimable cache.
`lsof` found no deleted-open files under that subtree. `docker image ls`
responds, but `docker system df --verbose` still times out after 45 seconds,
so image/container/build-cache attribution remains unavailable.

At 04:31 UTC, `/` was full and out of inodes; `/media/sda1` had 6.1 GiB free;
the shared ext4 device had 22 GiB available. After the replay below, the
04:52 check showed 6.8 GiB free on `/media/sda1` and 20 GiB on the shared
volume. No cleanup was performed.

## Existing bounded-build route

The local `docker-build:latest` image exists (AMD64, 524 MB, image ID
`d92fdafadc387f3dec64b2e20673c9fea3178db4cfe7bcfaaa3cf2236d2c8e4f`), and
`docker compose ... config --images` resolves the repo's services to
`docker-run` and `docker-build`. Compose `run` documents `--build` as an
explicit option and supports `--pull never`; therefore a future compile can
avoid the unbounded BuildKit image-creation step by running the cached image
without either `--build` or a pull. The existing `build` service configuration
sets one CPU, `mem_limit=memswap_limit=3 GiB`, and
`CMAKE_BUILD_PARALLEL_LEVEL=1`.

Candidate command, **not run in this investigation**:

```sh
docker compose -f recomp/docker/compose.yaml run \
  --pull never --no-deps --rm build bash -lc \
  'cmake --build --preset linux-x86_64-docker --target kofxi_boot --parallel 1'
```

The build directory `build/recomp-docker` already exists (194 MiB) on the
project filesystem. The host root is still full and the project filesystem is
99% used; this route reduces build-image and compiler concurrency risk but does
not establish adequate disk headroom. Do not launch it until the root/inode
condition and output-space budget are acceptable. The image was created before
the Dockerfile's commit timestamp, so its exact Dockerfile provenance is not
attested.

## Replay using the existing Docker-preset binary

No build or container was started. The existing
`build/recomp-docker/games/kofxi/kofxi_boot` (SHA-256
`9db025961f9a8470599b9c56553eda83509a99f79547b611d08a44cdd605e14f`) was
replayed directly through the session runner:

```sh
RUN=artifacts/arcade-runs/linux-p1-replay-docker-20261115T043734
KOFXI_STATE_HASH="$RUN/state-hash.txt" \
KOFXI_STATE_HASH_EVERY=1 KOFXI_STATE_HASH_FROM=0 \
PYTHONDONTWRITEBYTECODE=1 \
python3 scripts/run_recomp_arcade.py \
  --replay artifacts/arcade-runs/mac-p1-v2-20261114T221149 \
  --out "$RUN" --binary build/recomp-docker/games/kofxi/kofxi_boot \
  --headless --allow-binary-mismatch
```

It completed all 19,010 input frames and again remained in `scene=0`. Its first
recorded-state difference from Mac is frame 2 (6,952,938 Mac cycles versus
6,952,943 Linux cycles); it reports the same 58 unmapped accesses in
`0xa05f7000..0xa05f7080`. All 19,016 event records in this replay are identical
to the prior Linux replay made with the older `build/recomp` binary. Thus the
scene-0 result persists on this newer Linux executable; this still does not
identify the divergence or prove cross-platform equivalence.

The Docker-preset CMake cache points to `/work/recomp`; the rematch source file
mtime is 04:27:08 UTC, its compiled object 04:27:16, the device archive
04:27:16 and the executable 04:27:18. Commit `e2bc9ec` was created at 04:30:41,
but the source content already matches that commit. No later commit changed
C++ runtime source; later changes in this path were docs, presets, tests,
patches or resource configuration. These timestamps strongly support that the
existing binary contains the runtime source relevant to the replay, but there
is no recorded build manifest tying it to a commit, so call it a
timestamp-supported diagnostic candidate, not a reproducible build proof.

Replay output is retained locally at
`artifacts/arcade-runs/linux-p1-replay-docker-20261115T043734/` (183 MiB,
ignored by Git). RAM hashes remain unclassified because the sampling boundary
is not proven to align with VBlank. No build, container, cleanup or host change
was performed.
