FROM ubuntu:24.04 AS build

WORKDIR /app

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        curl \
        ninja-build \
        ca-certificates \
        git \
        curl \
        zip \
        unzip \
        tar \
        python3 \
        python3-venv \
        pkg-config \
    && rm -rf /var/lib/apt/lists/*

RUN python3 -m venv /opt/venv \
    && /opt/venv/bin/pip install --upgrade pip \
    && /opt/venv/bin/pip install cmake \
    && ln -s /opt/venv/bin/cmake /usr/local/bin/cmake

WORKDIR /opt/vcpkg
RUN git clone --depth 1 https://github.com/microsoft/vcpkg.git . \
    && ./bootstrap-vcpkg.sh

ENV VCPKG_ROOT="/opt/vcpkg"
ENV PATH="${VCPKG_ROOT}:${PATH}"
ENV CMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake

RUN echo $PATH

WORKDIR /app

# Copy dependency manifest first to cache package builds
COPY vcpkg.json /app/

# Install dependencies (will be cached unless vcpkg.json changes)
RUN vcpkg install

# Copy the rest of the source code
COPY . .

RUN cmake --preset release

RUN cmake --build --preset release

FROM ubuntu:24.04 AS runtime

WORKDIR /app

RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates ffmpeg\
    && rm -rf /var/lib/apt/lists/*

COPY --from=ghcr.io/astral-sh/uv:latest /uv /uvx /bin/

ARG BUILD_DIR=build/cmake-build-prod

COPY --from=build /app/build/release /app/${BUILD_DIR}

COPY python-rabbitmq/sidecar.py /app/${BUILD_DIR}/

WORKDIR /app/${BUILD_DIR}

RUN echo '#!/bin/bash\n\
echo "Starting C++ HTTP Server..."\n\
./loudness-analysis &\n\
\n\
echo "Waiting 2 seconds for C++ server to boot..."\n\
sleep 2\n\
\n\
echo "Starting Python RabbitMQ Sidecar..."\n\
RABBIT_URL="${RABBITMQ_URL:-$INDEXING_RABBITMQ_URL}"\n\
uv run sidecar.py "$RABBIT_URL" "$CPP_ENDPOINT" "$LOG_LEVEL"\n\
' > start.sh && chmod +x start.sh

ENV API_SECRET_KEY=your_secret_key_here
ENV LOG_LEVEL=INFO

EXPOSE 8080

ENTRYPOINT ["./start.sh"]
#ENTRYPOINT ["./loudness-analysis"]
