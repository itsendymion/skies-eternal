# 0001: Consume the decomp as a pinned submodule

Status: accepted (2026-10-02)

The decomp lives at `extern/skiesrebuilt-direct`, a git submodule pinned to one commit
(initially `decea081`). The build reads its sources in place and never modifies them.

- **Reproducible:** a commit of this repo fixes exactly which decomp sources it builds.
- **Independent:** the decomp keeps its own history and acceptance gate. Port-only
  changes go in this repo, not upstream.
- **Clean:** the decomp tracks no retail files, so the submodule brings none.

For iteration, `-DSKIES_DECOMP_DIR=<path>` builds against another checkout without
moving the pin. Release builds use the pin.

A pin bump is its own commit, together with the regenerated `docs/inventory/`, so
coverage changes are reviewable.
