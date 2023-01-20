# The image the subject check builds the delivered binaries in. Debian's gcc neither fortifies
# nor protects the stack by default (Ubuntu's does), so the functions recorded are the ones the
# project's own Makefiles and flags produce. Pinned by digest; Dependabot proposes updates.
FROM debian:13-slim@sha256:8aa5a7bf5a1955bddbe7d74fcdd0b91ab30e74362a8b73af672b0481b35b44a0
# The versions come from the Debian release of the image; functions.json records the compiler.
# hadolint ignore=DL3008
RUN apt-get update \
    && apt-get install -y --no-install-recommends binutils gcc libc6-dev make python3 \
    && rm -rf /var/lib/apt/lists/*
