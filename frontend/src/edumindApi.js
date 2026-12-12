const API_BASE_URL =
  import.meta.env.VITE_API_BASE_URL ??
  (typeof window !== "undefined" && window.location.hostname === "localhost"
    ? "http://localhost:8080/api"
    : "http://127.0.0.1:8080/api");

async function request(path, options = {}) {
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
      "Unable to connect to EduMind Nexus backend. Please verify that the backend server is running on port 8080."
    );
    error.status = 0;
    error.isNetworkError = true;
    error.cause = networkError;
    throw error;
  }

  const responseText = await response.text();
  let data = null;
  if (responseText) {
    try {
      data = JSON.parse(responseText);
    } catch {
      throw new Error("The API returned an invalid response");
    }
  }
  if (!response.ok) {
    const error = new Error(data?.error || `API request failed (${response.status})`);
    error.status = response.status;
    throw error;
  }
  return data;
}

export const login = (username, password) =>
  request("/auth/login", {
    method: "POST",
    body: JSON.stringify({ username, password }),
  });

export const getCurrentUser = () => request("/auth/me");

export const logout = () => request("/auth/logout", { method: "POST" });

export const changePassword = (currentPassword, newPassword) =>
  request("/auth/change-password", {
    method: "POST",
    body: JSON.stringify({
      current_password: currentPassword,
      new_password: newPassword,
    }),
  });

export const getStudent = (studentId) =>
  request(`/students/${encodeURIComponent(studentId)}`);

export const getAttendance = (studentId) =>
  request(`/students/${encodeURIComponent(studentId)}/attendance`);

export const getExamResults = (studentId) =>
  request(`/students/${encodeURIComponent(studentId)}/results`);

export const getFees = (studentId) =>
  request(`/students/${encodeURIComponent(studentId)}/fees`);

export const getTimetable = (studentId) =>
  request(`/students/${encodeURIComponent(studentId)}/timetable`);

export const getAnnouncements = () => request("/announcements");

export const getFaqs = () => request("/faqs");

export const askStudentFaq = (question, history = [], studentId) =>
  request("/chat", {
    method: "POST",
    body: JSON.stringify({
      question,
      history: history.slice(-6),
      ...(studentId ? { student_id: Number(studentId) } : {}),
    }),
  });

export const trackActivity = ({ type = "page_view", page, action }) =>
  request("/activity", {
    method: "POST",
    body: JSON.stringify({ type, page, action }),
  }).catch(() => null);

export const getAdminAnalytics = () => request("/admin/analytics");
