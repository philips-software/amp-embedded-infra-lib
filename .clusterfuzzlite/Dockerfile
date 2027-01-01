FROM gcr.io/oss-fuzz-base/base-builder@sha256:1adb339640ec21628528c1c83cb714059762cc8e678415aa6b0e8f2129b66501

HEALTHCHECK NONE

RUN apt-get update && apt-get upgrade -y --no-install-recommends \
        ninja-build \
 && rm -rf /var/lib/apt/lists/*

COPY . $SRC/amp-embedded-infra-lib
COPY .clusterfuzzlite/build.sh $SRC/

WORKDIR $SRC/amp-embedded-infra-lib
