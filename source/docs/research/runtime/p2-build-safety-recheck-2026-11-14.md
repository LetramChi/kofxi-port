# P2 build-resource recheck (14-nov-2026)

## Findings

The host has no native `g++`, `clang++`, CMake, Ninja or Make. Docker is available: server 27.5.1 reports about 7.73 GB of host memory, and the cached `docker-build:latest` image contains GCC 12.2 and CMake 3.25. A metadata/tool-availability probe completed in a container constrained to 1 GiB memory, 1 GiB swap, one CPU and 128 PIDs. This establishes a bounded compiler environment, not that Flycast or its submodules build successfully.

The same container reported its overlay filesystem at 98% utilization with 12 GB available. That is a container-visible overlay reading, not a separate measurement of every host filesystem; it is nevertheless a reason not to fetch Flycast submodules or start a full build before checking storage deliberately.

The host memory snapshot taken before the container probe showed 7.55 GB total, 3.97 GB available, 8 GB swap total and 7.17 GB free. These are point-in-time readings, not a thermal or restart diagnosis.

A previous `ulimit -v 262144` restriction caused the Go-based Docker CLI to fail reserving its virtual-memory page summary. Removing that shell virtual-memory limit let the CLI work. This was a process-level tool failure, not evidence of the reported computer restart. For future build isolation, use Docker cgroup limits (`--memory`, `--memory-swap`, `--cpus`) rather than a small `RLIMIT_AS` on Docker's client.

## Scope and safety decision

The user reports another computer restart and suspects memory or temperature; the cause is unverified. No Flycast build, submodule fetch, benchmark, or further container workload was attempted after the report. The P2 checkout remains unbuilt and its submodules uninitialized. The Flycast README now uses `make -j1 flycast` as a conservative recipe. Defer the build until storage is reviewed, and use a bounded container if compiling; do not treat this probe as P2 implementation or acceptance.

## Build-resource defaults now verified

Native recomp builds default to one job (`RECOMP_JOBS=1`). The Docker compile/test service defaults to one CMake job, one CPU and a hard 3 GiB aggregate RAM+swap cap (`mem_limit` and `memswap_limit` both use `RECOMP_DOCKER_MEMORY_LIMIT=3g`); overrides remain possible but should not exceed checked host headroom. Explicit high-parallelism recipes do not inherit these defaults.

`docker compose -f recomp/docker/compose.yaml config --format json` rendered the default build service as `mem_limit=3221225472`, `memswap_limit=3221225472`, `cpus=1.0`, `CMAKE_BUILD_PARALLEL_LEVEL=1`. Setting `RECOMP_DOCKER_MEMORY_LIMIT=2g` rendered both memory fields as `2147483648`. Configuration validation only: no image build, container launch, compile or runtime. The cap does not cover image creation or the emulator runtime.

## Image-build resource boundary

`docker buildx inspect default` reports the `docker` driver with BuildKit; the
builder list shows the same default. `docker compose build --help` exposes
`--memory` but explicitly marks it unsupported by BuildKit, and exposes no
`--memory-swap`. Thus the `mem_limit`/`memswap_limit` pair bounds the compile/test
container after an image is available; it does not bound Docker image creation.
No image build, builder creation/bootstrap, or container launch was attempted.
Defer image rebuilds until a separately resource-limited builder is configured
and its limits can be verified without risking the host or filling the overlay.

## Candidate bounded BuildKit builder (not activated)

The installed versions are Buildx 0.16.1 and Compose 2.32.4; Compose exposes
`build --builder`. Docker's
[container-driver documentation](https://docs.docker.com/build/builders/drivers/docker-container/)
lists `memory`, `memory-swap`, `cpu-quota`, and `cpu-period` driver options.
Candidate setup is a dedicated `docker-container` builder with those four
limits, selected by `docker compose build --builder <name>`. Its first build
pulls the BuildKit image and creates a persistent builder container.
The builder was not created or bootstrapped. `docker info` reports Docker's
data directory as `/var/lib/docker`; `df -h` shows that mount has 11 GiB free
of 457 GiB (98% used). The session runtime's separate `/` filesystem is full
(1.5 GiB total, 0 available). `docker system df` timed out after 15 seconds, so
image/cache usage is unknown. No Docker state changed. Given the nearly full
Docker volume, unknown cache usage, and the user's request to avoid stressing
the host, do not set up the builder or build until storage usage is understood
and sufficient headroom is confirmed. Live builder limits remain unverified.
