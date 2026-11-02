# Borrow & Give
**Share more. Spend less. Waste less.**

This starter contains a C++17 backend, SQLite persistence, manually implemented Data Structures, and instructions for connecting the Lovable frontend you already generated.

IMPORTANT: Your original Lovable React/TanStack source files were not uploaded here, so this package does not contain or replace that frontend. Keep your Lovable project and follow `frontend-integration/README.md`.

## Build requirements
- C++17 compiler
- CMake 3.20+
- SQLite development package
- Internet on first CMake configure (CMake downloads cpp-httplib and nlohmann/json)

From `backend/`:
```bash
cmake -S . -B build
cmake --build build --config Release
```
Run `./build/borrow_give` (Windows: `build\Release\borrow_give.exe` or `build\borrow_give.exe`).

Server: `http://localhost:8080`

## Connect Lovable
Create `.env` in the Lovable frontend root:
```env
VITE_API_BASE_URL=http://localhost:8080/api
```
Restart the frontend dev server. Your supplied `client.ts` already supports this base URL.

## Included endpoints
- GET `/api/health`
- GET `/api/colleges`
- GET `/api/items` (supports q, category, college, type)
- GET `/api/items/:id`
- POST `/api/items`
- GET `/api/me`
- GET `/api/me/requests`
- GET `/api/me/transactions`
- GET `/api/me/dashboard`
- POST `/api/requests`
- PATCH `/api/requests/:id`

## Demo limitation
This is a classroom MVP starter, not production software. It uses demo student `S001` as the current user; it does not implement authentication. Do not deploy publicly or enter real personal information until authentication, authorization, validation, HTTPS, rate limiting and security review are added.

SQLite database `borrow_give.db` is created in the backend working directory on first run. Do not commit a database containing real student information.
