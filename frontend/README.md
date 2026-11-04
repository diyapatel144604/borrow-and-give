# Borrow & Give web homepage (stage 1)

This folder adds a responsive React + Vite homepage alongside the existing C++ backend. The first stage is intentionally limited to browsing/searching the homepage; accounts, posting listings, messaging, and real rental transactions are not included yet.

## Beginner-friendly stack

- **React** for reusable page sections and item cards.
- **Vite** for a fast local development server and production builds.
- **Plain CSS** for the responsive layout and forest-green / cream / white theme.
- **Existing C++17 + SQLite API** for campus listings (`GET /api/items`). The homepage shows sample preview items if the API is offline or has no listings.

## Run the homepage

Install Node.js (the current LTS version), then from the repository root:

```bash
cd frontend
npm install
npm run dev
```

Open the local URL printed by Vite (usually `http://localhost:5173`). Press `Ctrl+C` to stop it.

## Show listings from the API

In a second terminal, build and run the existing backend. Install CMake 3.20+, a C++17 compiler, and SQLite development files first; the initial CMake configure downloads two dependencies.

```bash
cd "BorrowAndGive_Ready_to_Upload (1)/backend"
cmake -S . -B build
cmake --build build --config Release
./build/borrow_give
```

On Windows, run `build\Release\borrow_give.exe` (or `build\borrow_give.exe`). The homepage reads `http://localhost:8080/api/items`. To use another API URL, set `VITE_API_BASE_URL` in a `frontend/.env` file, for example:

```env
VITE_API_BASE_URL=http://localhost:8080/api
```

Restart Vite after changing `.env`. The starter backend uses a demo student, has incomplete request/dashboard endpoints, and is not production-ready; don't use real student information or deploy it publicly yet.

## Build check

```bash
cd frontend
npm run build
```

The generated static site is written to `frontend/dist/`.
