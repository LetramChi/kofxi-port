# P2 off-host build-route check (15-nov-2026)

## Finding

No preconfigured off-host build route was found in this checkout or session:

- Reading `ssh://` reports no SSH hosts configured.
- A read-only search for common checked-in CI definitions found no `.github` workflow tree, `.gitlab-ci.yml`, `.circleci` config, `azure-pipelines.yml`, `.buildkite` config, `appveyor.yml`, or `Jenkinsfile`.

This does not establish the state of externally configured hosted runners or credentials. No remote job, credential lookup, network build, or local Docker action was attempted.

## Consequence

There is no configured remote runner to compile the P2 Flycast patch without using the current workstation. The latest local safety report still applies: the root filesystem is full, project/Docker mounts are 99% used, Docker cache usage is unknown, and no native C++ build toolchain is installed. Keep P2 instrumentation/build deferred until a safe build route and adequate storage are established.

## Evidence and limits

- Read-only `read("ssh://")`: no SSH hosts configured.
- Read-only glob of common CI configuration paths: none found.
- No `.github/workflows` path exists in the checkout.
- This is a repository/session configuration check, not proof that the GitHub project has no external CI settings.
