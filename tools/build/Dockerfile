# tools/build/Dockerfile - the canonical place to build a Nomad release, so anyone can rebuild a
# tag and compare bytes (docs/building-and-verifying.md). tools/build.sh --docker builds this
# image and runs itself inside it; the toolchain itself still comes from toolchain.lock, so
# only the few host tools below come from Debian.
# Debian 13 slim, pinned by digest (resolved 2026-11-26; re-check when you change it).
FROM debian:trixie-slim@sha256:8aa5a7bf5a1955bddbe7d74fcdd0b91ab30e74362a8b73af672b0481b35b44a0
RUN apt-get update \
 && apt-get install -y --no-install-recommends bash ca-certificates curl git python3 \
 && rm -rf /var/lib/apt/lists/*
ENV LC_ALL=C TZ=UTC
WORKDIR /work
