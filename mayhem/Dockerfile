# syntax=docker/dockerfile:1.7
#
# Commit image for COLMAP (C++17, CMake). Built on the org base; see mayhem/build.sh.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# Upstream's dependencies (docker/Dockerfile), from apt. Debian's default Boost is 1.83, but
# COLMAP requires >= 1.84, so the versioned 1.88 dev packages are used (no FETCH_BOOST download).
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends \
        cmake ninja-build unzip \
        libboost1.88-dev libboost-graph1.88-dev libboost-program-options1.88-dev \
        libeigen3-dev libopenimageio-dev openimageio-tools libopencv-core-dev libgl-dev libglx-dev libglew-dev libmetis-dev libgoogle-glog-dev libgflags-dev \
        libsqlite3-dev libceres-dev libsuitesparse-dev libomp-19-dev libopenblas-dev \
        libgtest-dev libgmock-dev \
 && rm -rf /var/lib/apt/lists/*

# PoseLib and faiss are CMake FetchContent dependencies upstream; pre-fetch the exact archives
# upstream pins (same URL + sha256 as src/thirdparty/CMakeLists.txt) so build.sh runs offline via
# FETCHCONTENT_SOURCE_DIR_<NAME> (SPEC §6.2 item 19). PoseLib's benchmark/ dir is renamed here,
# as upstream's CMake would do at configure time, because deps/ is read-only.
ARG POSELIB_REV=1bb8881f08e68f0b3d9b2ecc411fc15e7766ef1b
ARG POSELIB_SHA256=ee46322581c7901fe24e91434eeec27163f820d481cba5faa43d37651fabc8e8
ARG FAISS_VER=1.15.1
ARG FAISS_SHA256=f46290cc461f5ae88bc52f400e2066c537746328e494f79faa1fa719815e7b66
RUN set -e; \
    d=/opt/toolchains/deps/poselib-${POSELIB_REV}; mkdir -p "$d" /tmp/dl; \
    curl -fsSL -o /tmp/dl/poselib.zip https://github.com/PoseLib/PoseLib/archive/${POSELIB_REV}.zip; \
    echo "${POSELIB_SHA256}  /tmp/dl/poselib.zip" | sha256sum -c -; \
    unzip -q /tmp/dl/poselib.zip -d /tmp/dl/p; mv /tmp/dl/p/* "$d/src"; \
    if [ -d "$d/src/benchmark" ]; then mv "$d/src/benchmark" "$d/src/poselib_benchmark"; fi; \
    d=/opt/toolchains/deps/faiss-${FAISS_VER}; mkdir -p "$d"; \
    curl -fsSL -o /tmp/dl/faiss.zip https://github.com/facebookresearch/faiss/archive/refs/tags/v${FAISS_VER}.zip; \
    echo "${FAISS_SHA256}  /tmp/dl/faiss.zip" | sha256sum -c -; \
    unzip -q /tmp/dl/faiss.zip -d /tmp/dl/f; mv /tmp/dl/f/* "$d/src"; \
    rm -rf /tmp/dl; chmod -R a+rX,a-w /opt/toolchains/deps
USER mayhem

WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh — repo ships no functional tests"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
