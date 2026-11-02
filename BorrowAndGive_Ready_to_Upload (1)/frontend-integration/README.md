# Connect your existing Lovable frontend

1. Keep your existing Lovable project unchanged.
2. In the frontend project root, create `.env`:
   ```env
   VITE_API_BASE_URL=http://localhost:8080/api
   ```
3. Build and run the backend using the root README instructions.
4. Restart the frontend development server.

The supplied `client.ts` already uses `VITE_API_BASE_URL` and appends service paths such as `/items`, `/me`, and `/requests`.

## Known integration gaps
- The backend currently uses demo student `S001`; this is not login/authentication.
- `GET /api/me/requests`, transactions and dashboard are starter responses and need to be completed before those screens show real records.
- `POST /api/requests` accepts optional `durationDays`; your current frontend service sends only `itemId` and `message`, so it defaults to one day.
- The current UI request statuses are pending/accepted/rejected. These are supported.
- Image upload is not implemented. Keep local Lovable image assets as placeholders.
- Do not add `/api` to individual service paths: the base URL already includes it.
