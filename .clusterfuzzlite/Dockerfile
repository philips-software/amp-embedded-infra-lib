FROM gcr.io/oss-fuzz-base/base-builder@sha256:036f688603a7b11d4128d130af99beb83f492b791ff874d8567982e6e6b01601

HEALTHCHECK NONE

RUN apt-get update && apt-get upgrade -y --no-install-recommends \
        ninja-build \
 && rm -rf /var/lib/apt/lists/*

COPY . $SRC/amp-embedded-infra-lib
COPY .clusterfuzzlite/build.sh $SRC/

WORKDIR $SRC/amp-embedded-infra-lib
