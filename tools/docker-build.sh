#!/usr/bin/env bash
# Build a pigeon-wii folder with the official devkitPro Docker image, on a
# machine without devkitPro (for example a Linux CI runner or a cloud agent).
# GRRLIB is built from source at a pinned tag inside the container.
#
# Usage: tools/docker-build.sh [folder]      (default: samples/hello3d)
#
# Set GRRLIB_SRC to a local GRRLIB checkout to use it instead of cloning
# (useful when the container cannot reach GitHub).
set -euo pipefail

TARGET_DIR="${1:-samples/hello3d}"
GRRLIB_TAG="v4.6.1"
IMAGE="devkitpro/devkitppc:latest"

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

EXTRA_MOUNT=()
if [[ -n "${GRRLIB_SRC:-}" ]]; then
  EXTRA_MOUNT=(-v "$(cd "${GRRLIB_SRC}" && pwd):/grrlib-src:ro")
fi

docker run --rm \
  -v "${REPO_ROOT}:/work" \
  "${EXTRA_MOUNT[@]}" \
  -w /work \
  -e GRRLIB_TAG="${GRRLIB_TAG}" \
  -e TARGET_DIR="${TARGET_DIR}" \
  "${IMAGE}" \
  bash -ec '
    if [ -d /grrlib-src ]; then
      cp -r /grrlib-src /tmp/grrlib
    else
      git clone --quiet --depth 1 --branch "$GRRLIB_TAG" https://github.com/GRRLIB/GRRLIB /tmp/grrlib
    fi
    make -s -C /tmp/grrlib/GRRLIB clean all install >/tmp/grrlib-build.log
    make -C "/work/$TARGET_DIR"
  '
