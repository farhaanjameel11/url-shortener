# ---------- Stage 1: build ----------
FROM ubuntu:24.04 AS builder
RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential cmake git ca-certificates pkg-config libpqxx-dev \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY CMakeLists.txt .
COPY include include
COPY src src
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF \
 && cmake --build build -j"$(nproc)"

# ---------- Stage 2: small runtime image ----------
FROM ubuntu:24.04
RUN apt-get update && apt-get install -y --no-install-recommends \
      libpqxx-7.8t64 curl ca-certificates \
 && rm -rf /var/lib/apt/lists/* \
 && useradd --system --no-create-home appuser
COPY --from=builder /src/build/url_shortener /usr/local/bin/url_shortener
USER appuser
EXPOSE 8080
HEALTHCHECK --interval=30s --timeout=3s --start-period=10s --retries=3 \
  CMD curl -fsS http://localhost:8080/health || exit 1
CMD ["url_shortener"]
