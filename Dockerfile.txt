FROM ubuntu:24.04 AS build

WORKDIR /app

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        curl \
        ninja-build \
        ca-certificates \
    && rm -rf /var/lib/apt/lists/*

# Install Latest CMake via pip to satisfy minimum version requirement >= 4.2
RUN apt-get update && apt-get install -y python3-pip python3-venv \
    && python3 -m venv /opt/venv \
    && /opt/venv/bin/pip install --upgrade pip \
    && /opt/venv/bin/pip install cmake

ENV PATH="/opt/venv/bin:$PATH"

COPY . .

ARG BUILD_TYPE=Release
ARG BUILD_DIR=build/cmake-build-prod

RUN apt-get install -y git
RUN cmake -S . -B "${BUILD_DIR}" -G Ninja -DCMAKE_BUILD_TYPE="${BUILD_TYPE}"
RUN cmake --build "${BUILD_DIR}"

FROM ubuntu:24.04 AS runtime

WORKDIR /app

RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates \
    && rm -rf /var/lib/apt/lists/*

ARG BUILD_DIR=build/cmake-build-prod

COPY --from=build /app/${BUILD_DIR} /app/${BUILD_DIR}

WORKDIR /app/${BUILD_DIR}

ENV API_SECRET_KEY=your_secret_key_here
ENV LOG_LEVEL=INFO

EXPOSE 8080

ENTRYPOINT ["./loudness-analysis"]
