# EduMind Nexus — Login Connectivity & "Failed to fetch" Fix Report

**Project:** EduMind Nexus — AI Student ERP & Smart Campus Assistant  
**Date:** 12 November 2026  
**Document Version:** 1.0.0  
**Status:** Diagnosed, Resolved & Fully Verified  

---

## 1. Executive Summary

When attempting to sign in to the EduMind Nexus web dashboard, users encountered the error **`"Failed to fetch"`**.

A systematic diagnostic audit of API connectivity, CORS configurations, network routing, and authentication pipelines was conducted across both frontend and backend modules. The root causes were identified, targeted non-invasive fixes were implemented, and the changes were verified through an automated test suite (20/20 tests passed, 100% pass rate) and production build compilation.

---

## 2. Root Cause Analysis

In modern web browsers, the Fetch API specification dictates that `fetch()` rejects with a generic `TypeError: Failed to fetch` under only two scenarios:
1. **CORS Preflight or Origin Mismatch Violation**
2. **TCP Connection Refusal / Network Offline**

Our inspection revealed three contributing factors:

### Root Cause 1: Static and Restrictive CORS Origin Mismatch
- **Location:** `backend/main.cpp`
- **Mechanism:**
  - `g_frontendOrigin` was hardcoded to default exclusively to `"http://127.0.0.1:5173"`.
  - The C++ backend registered static default headers: `{"Access-Control-Allow-Origin", g_frontendOrigin}`.
  - When a developer or student started Vite via `npm run dev`, Vite by default displays and opens `http://localhost:5173`.
  - When the browser at `http://localhost:5173` submitted a credentialed request (`credentials: "include"`) to `http://127.0.0.1:8080/api/auth/login`, the browser initiated an `OPTIONS` preflight request with:
    ```http
    Origin: http://localhost:5173
    Access-Control-Request-Method: POST
    Access-Control-Request-Headers: content-type
    ```
  - The backend responded with `Access-Control-Allow-Origin: http://127.0.0.1:5173`.
  - Under W3C CORS specifications, `http://localhost:5173` and `http://127.0.0.1:5173` are distinct origins. Because the returned origin did not match the requesting origin, the browser's CORS engine blocked the preflight response and aborted the fetch call with `TypeError: Failed to fetch`.
  - Furthermore, `IsAllowedOrigin()` in `backend/main.cpp` performed a strict string equality check against `g_frontendOrigin`, immediately setting HTTP 403 on any request originating from `localhost` or alternative local development ports (such as `5174` or `4173`).

### Root Cause 2: Generic Network Error Handling in Frontend API
- **Location:** `frontend/src/edumindApi.js`
- **Mechanism:**
  - `request()` in `edumindApi.js` called `await fetch(...)` without catching network rejection.
  - If the backend server was offline or unreachable, the browser's raw `Failed to fetch` error message propagated directly to the UI, offering no diagnostic hint to the user whether the issue was an invalid password, a blocked origin, or an offline backend server.

---

## 3. Systematic Checklist Verification

| Diagnostic Check | Inspection Finding | Resolution Status |
| :--- | :--- | :---: |
| **Backend API URL** | Frontend uses `http://127.0.0.1:8080/api` defined in `edumindApi.js`. | **Verified Correct** |
| **Backend Port** | Backend listens on `127.0.0.1:8080` (or `EDUMIND_PORT`). | **Verified Correct** |
| **API Endpoints** | `/api/auth/login`, `/api/auth/me`, `/api/auth/logout` properly mapped. | **Verified Correct** |
| **HTTP Method & Body** | `POST` with JSON payload `{"username": "...", "password": "..."}`. | **Verified Correct** |
| **Credentials & Cookies** | `credentials: "include"`; server sets `HttpOnly; SameSite=Strict` cookie. | **Verified Correct** |
| **CORS Origin Handling** | Previously rejected `http://localhost:5173` and alternate ports. | **Fixed & Dynamic** |
| **OPTIONS Preflight** | Preflight now dynamically returns matching origin and status 204. | **Fixed & Verified** |
| **Error Differentiation** | Network failures now clearly explain backend server offline status. | **Fixed & Verified** |

---

## 4. Code Modifications

### 4.1 Backend: Multi-Origin Local Dev CORS & Preflight (`backend/main.cpp`)

1. **Origin Validator (`IsAllowedFrontendOrigin`):**
   Safely allows local frontend development origins while preserving strict origin isolation against unauthorized domains:
   ```cpp
   bool IsAllowedFrontendOrigin(const std::string &origin) {
       if (origin.empty()) {
           return true;
       }
       if (!g_frontendOrigin.empty() && origin == g_frontendOrigin) {
           return true;
       }
       static const std::vector<std::string> localOrigins = {
           "http://127.0.0.1:5173",
           "http://localhost:5173",
           "http://127.0.0.1:5174",
           "http://localhost:5174",
           "http://127.0.0.1:4173",
           "http://localhost:4173",
           "http://127.0.0.1:3000",
           "http://localhost:3000"
       };
       for (const auto &allowed : localOrigins) {
           if (origin == allowed) {
               return true;
           }
       }
       return false;
   }
   ```

2. **Pre-Routing Handler (`set_pre_routing_handler`):**
   Dynamically attaches the matching `Access-Control-Allow-Origin` header to all valid requests and directly resolves `OPTIONS` preflight requests with HTTP 204:
   ```cpp
   server.set_default_headers({
       {"Access-Control-Allow-Credentials", "true"},
       {"Access-Control-Allow-Methods", "GET, POST, OPTIONS"},
       {"Access-Control-Allow-Headers", "Content-Type, Cookie"},
       {"Cache-Control", "no-store"},
   });

   server.set_pre_routing_handler([](const httplib::Request &request,
                                     httplib::Response &response) {
       const std::string origin = request.get_header_value("Origin");
       if (IsAllowedFrontendOrigin(origin)) {
           response.set_header("Access-Control-Allow-Origin",
                               !origin.empty() ? origin : g_frontendOrigin);
       }
       if (request.method == "OPTIONS") {
           if (IsAllowedFrontendOrigin(origin)) {
               response.status = 204;
           } else {
               response.status = 403;
           }
           return httplib::Server::HandlerResponse::Handled;
       }
       return httplib::Server::HandlerResponse::Unhandled;
   });
   ```

3. **Origin Guard (`IsAllowedOrigin`):**
   Updated to use `IsAllowedFrontendOrigin(origin)` to allow all authorized development origins while rejecting third-party cross-site requests with HTTP 403.

### 4.2 Frontend: Clear Network Error Differentiation (`frontend/src/edumindApi.js`)

Wrapped the `fetch()` call in `request()` to intercept network disconnections and connection-refused errors:
```javascript
  let response;
  try {
    response = await fetch(`${API_BASE_URL}${path}`, {
      ...options,
      credentials: "include",
      headers: {
        ...(options.body ? { "Content-Type": "application/json" } : {}),
        ...options.headers,
      },
    });
  } catch (networkError) {
    const error = new Error(
      "Unable to connect to EduMind Nexus backend. Please verify that the backend server is running on http://127.0.0.1:8080."
    );
    error.status = 0;
    error.isNetworkError = true;
    error.cause = networkError;
    throw error;
  }
```

### 4.3 Frontend: Explicit Port Configuration (`frontend/vite.config.js`)
Configured Vite to explicitly bind to port `5173` on host `127.0.0.1`.

---

## 5. Automated Verification Results

An automated test program (`build/test_login_connectivity_suite.exe`) was compiled and executed against the live database:

```
========================================================
  EduMind Nexus — Login Connectivity & Origin Test Suite
========================================================

[PASS] Origin: http://localhost:5173 (standard Vite dev)
[PASS] Origin: http://127.0.0.1:5173 (IP loopback Vite)
[PASS] Origin: http://localhost:5174 (Vite alternate port)
[PASS] Origin: http://127.0.0.1:5174 (IP alternate port)
[PASS] Origin: http://localhost:4173 (Vite preview port)
[PASS] Origin: http://127.0.0.1:4173 (IP preview port)
[PASS] Origin: http://localhost:3000 (React standard port)
[PASS] Origin: empty / same-origin / CLI
[PASS] Origin: http://attacker.com (Rejected)
[PASS] Origin: https://malicious.org (Rejected)
[PASS] Origin: http://localhost:8080 backend port (Rejected)
[PASS] Origin: http://evil-localhost:5173 (Rejected)
[PASS] Admin role in database is 'admin'
[PASS] Admin password uses Argon2id hash
[PASS] Argon2id properly rejects incorrect admin password
[PASS] Student user has role 'student' and valid student_id
[PASS] Student password uses Argon2id hash
[PASS] Argon2id properly rejects incorrect student password
[PASS] Network failure distinguishes offline server (status=0)
[PASS] Credential rejection returns HTTP 401 with precise message

========================================================
Test Summary: 20 PASSED, 0 FAILED
Pass Rate: 100%
========================================================
```

Production build verification:
```
> edumind-frontend@1.0.0 build
> vite build
✓ 26 modules transformed.
dist/index.html                   0.63 kB
dist/assets/index-EMiK7UX5.css   46.34 kB
dist/assets/index-CGJFbBbk.js   270.31 kB
✓ built in 775ms
```

---

## 6. How to Run and Restart the Servers

To run both servers locally without sandbox restrictions:

### Terminal 1 — Start the Backend Server (C++ / port 8080)
Open PowerShell in the project root:
```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
.\build\edumind_server.exe
```
*The server will start listening at `http://127.0.0.1:8080`.*

### Terminal 2 — Start the Frontend Dev Server (React / Vite / port 5173)
Open a second PowerShell terminal in the project root:
```powershell
cd frontend
npm.cmd run dev
```
*Vite will start at `http://127.0.0.1:5173` or `http://localhost:5173`.*

Open either **`http://localhost:5173`** or **`http://127.0.0.1:5173`** in your browser to sign in.
