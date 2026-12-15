# URL Shortener

![CI](https://github.com/farhaanjameel11/url-shortener/actions/workflows/ci.yml/badge.svg)

A URL shortening and redirection service written in C++17, backed by PostgreSQL, packaged with Docker, and tested and published automatically by GitHub Actions.

## Architecture

```
Client --> C++ API (container) --> PostgreSQL (container, data in a volume)

GitHub Actions: unit tests --> smoke test (full Compose stack) --> push image to GHCR
```

## Quick start

```bash
cp .env.example .env        # then set POSTGRES_PASSWORD (letters and digits only)
docker compose up --build
curl -i localhost:8080/health
```

## API

| Method | Path | Description |
|---|---|---|
| POST | `/shorten` | Body `{"url":"https://..."}`. Returns `201` with `code` and `short_url` |
| GET | `/{code}` | `302` redirect to the original URL, `404` if unknown |
| GET | `/health` | `200` if the app can reach the database, `503` otherwise |

```bash
curl -X POST localhost:8080/shorten -H 'Content-Type: application/json' \
  -d '{"url":"https://example.com/a/very/long/path"}'
# {"code":"1","short_url":"http://localhost:8080/1"}

curl -i localhost:8080/1
# HTTP/1.1 302 Found
# Location: https://example.com/a/very/long/path
```

## Tech stack

C++17, CMake, cpp-httplib, nlohmann/json, libpqxx, PostgreSQL 16, GoogleTest, Docker (multi-stage build), Docker Compose, GitHub Actions, GitHub Container Registry.

## CI/CD

On every pull request and push to `main`:
1. **test**: builds the code and runs the GoogleTest unit tests.
2. **smoke-test**: starts the full Docker Compose stack and checks health, shorten, redirect and 404.
3. **docker** (only on `main`): builds the image and pushes it to `ghcr.io/farhaanjameel11/url-shortener`, tagged `latest` and with the commit SHA.

## Design decisions

- **Base62 of the database ID** gives short codes that can never collide. Lookups decode the code and use the primary key.
- **302 redirect, not 301**, so browsers do not cache it and every click reaches the server and is counted.
- **Parameterized SQL** prevents SQL injection. The click counter is incremented inside one SQL statement, so concurrent visits cannot overwrite each other.
- **Only `http://` and `https://` URLs** are accepted, which blocks schemes such as `javascript:`.
- **Multi-stage Dockerfile** keeps compilers out of the final image, which runs as a non-root user with a health check.
- **Configuration through environment variables**, so the same image runs anywhere.

## Limitations and next steps

- A new database connection is opened per request (next: connection pool).
- No caching (next: Redis for hot links).
- No rate limiting or authentication.
- Single app instance and single database, and not deployed to a cloud server.
