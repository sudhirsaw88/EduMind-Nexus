import React, { useEffect, useState } from "react";
import DashboardViews, { ChangePasswordForm, ChatInterface } from "./DashboardViews.jsx";
import {
  askStudentFaq,
  changePassword,
  getAdminAnalytics,
  getAnnouncements,
  getAttendance,
  getCurrentUser,
  getExamResults,
  getFees,
  getStudent,
  getTimetable,
  login,
  logout,
  trackActivity,
} from "./edumindApi.js";

const navigation = [
  { label: "Home", href: "#home", view: "home", icon: "grid" },
  { label: "Student Info", href: "#student-info", view: "student-info", icon: "user" },
  { label: "Attendance", href: "#attendance", view: "attendance", icon: "calendar" },
  { label: "Exam Results", href: "#results", view: "results", icon: "book" },
  { label: "Fees", href: "#fees", view: "fees", icon: "wallet" },
  { label: "Time Table", href: "#timetable", view: "timetable", icon: "clock" },
  { label: "Announcements", href: "#announcements", view: "announcements", icon: "bell" },
  { label: "AI Assistant", href: "#assistant", view: "assistant", icon: "sparkle" },
  { label: "Analytics", href: "#analytics", view: "analytics", icon: "activity", adminOnly: true },
  { label: "Settings", href: "#settings", view: "settings", icon: "settings" },
];

const validViews = new Set(navigation.map((item) => item.view).concat("profile"));

function viewFromHash(userRole) {
  const hash = window.location.hash.slice(1);
  if (hash === "overview" || hash === "") return "home";
  if (hash === "courses") return "results";
  if (hash === "analytics" && userRole !== "admin") return "home";
  return validViews.has(hash) ? hash : "home";
}

const iconPaths = {
  grid: "M3 3h7v7H3zM14 3h7v7h-7zM14 14h7v7h-7zM3 14h7v7H3z",
  user: "M20 21v-2a4 4 0 0 0-4-4H8a4 4 0 0 0-4 4v2m8-10a4 4 0 1 0 0-8 4 4 0 0 0 0 8z",
  calendar: "M8 2v4m8-4v4M3 10h18M5 4h14a2 2 0 0 1 2 2v13a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V6a2 2 0 0 1 2-2z",
  book: "M4 19.5A2.5 2.5 0 0 1 6.5 17H20M6.5 2H20v20H6.5A2.5 2.5 0 0 1 4 19.5v-15A2.5 2.5 0 0 1 6.5 2z",
  wallet: "M20 8V5a2 2 0 0 0-2-2H5a3 3 0 0 0 0 6h15v9a2 2 0 0 1-2 2H5a3 3 0 0 1-3-3V6m18 4h-5a2 2 0 0 0 0 4h5zm-5 2h.01",
  bell: "M18 8a6 6 0 0 0-12 0c0 7-3 7-3 9h18c0-2-3-2-3-9m-8 12a2 2 0 0 0 4 0",
  sparkle: "m12 3 1.9 5.8L20 11l-6.1 2.2L12 19l-1.9-5.8L4 11l6.1-2.2L12 3zm7 12 .9 2.1L22 18l-2.1.9L19 21l-.9-2.1L16 18l2.1-.9L19 15z",
  activity: "M22 12h-4l-3 9L9 3l-3 9H2",
  settings: "M12 8a4 4 0 1 0 0 8 4 4 0 0 0 0-8zm0-6v2m0 16v2m10-10h-2M4 12H2m17.1-7.1-1.4 1.4M6.3 17.7l-1.4 1.4m14.2 0-1.4-1.4M6.3 6.3 4.9 4.9",
  arrow: "M7 17 17 7M7 7h10v10",
  clock: "M12 8v4l3 2m6-2a9 9 0 1 1-18 0 9 9 0 0 1 18 0z",
  send: "m22 2-7 20-4-9-9-4 20-7ZM22 2 11 13",
  refresh: "M20 7v5h-5M4 17v-5h5m-4.1-3A8 8 0 0 1 18.3 6L20 12M4 12l1.7 6A8 8 0 0 0 19.1 15",
  search: "m21 21-4.3-4.3m2.3-5.2a8 8 0 1 1-16 0 8 8 0 0 1 16 0z",
  chevron: "m9 18 6-6-6-6",
  arrowRight: "M5 12h14m-7-7 7 7-7 7",
};

function Icon({ name, size = 18 }) {
  return (
    <svg
      aria-hidden="true"
      width={size}
      height={size}
      viewBox="0 0 24 24"
      fill="none"
      stroke="currentColor"
      strokeWidth="1.7"
      strokeLinecap="round"
      strokeLinejoin="round"
    >
      <path d={iconPaths[name]} />
    </svg>
  );
}

function initials(name = "") {
  return name
    .split(/\s+/)
    .filter(Boolean)
    .slice(0, 2)
    .map((part) => part[0])
    .join("")
    .toUpperCase();
}

function formatCurrency(value = 0) {
  return new Intl.NumberFormat("en-IN", {
    style: "currency",
    currency: "INR",
    maximumFractionDigits: 0,
  }).format(value);
}

function formatDate(value, options = { day: "numeric", month: "short" }) {
  if (!value) return "Date not available";
  const date = new Date(value);
  return Number.isNaN(date.getTime())
    ? value
    : new Intl.DateTimeFormat("en-IN", options).format(date);
}

function CardHeading({ eyebrow, title, action }) {
  return (
    <div className="card-heading">
      <div>
        {eyebrow && <p className="eyebrow">{eyebrow}</p>}
        <h2>{title}</h2>
      </div>
      {action}
    </div>
  );
}

function EmptyState({ children }) {
  return <p className="empty-state">{children}</p>;
}

function LoginPage({ onLogin, initialError }) {
  const [username, setUsername] = useState("");
  const [password, setPassword] = useState("");
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState("");

  async function submitLogin(event) {
    event.preventDefault();
    if (busy) return;
    setBusy(true);
    setError("");
    try {
      await onLogin(username, password);
    } catch (loginError) {
      setError(loginError.message);
    } finally {
      setBusy(false);
    }
  }

  return (
    <main className="login-page">
      <section className="login-card" aria-labelledby="login-title">
        <a className="brand login-brand" href="#login" aria-label="EduMind Nexus">
          <span className="brand-mark">✦</span>
          <span className="brand-name">EduMind <b>Nexus</b><small>Learn · Plan · Excel</small></span>
        </a>
        <p className="eyebrow">YOUR CAMPUS, AT A GLANCE</p>
        <h1 id="login-title">Welcome back</h1>
        <p className="login-description">Sign in to securely view your student dashboard.</p>
        <form className="login-form" onSubmit={submitLogin}>
          <label htmlFor="login-username">Username</label>
          <input
            id="login-username"
            autoComplete="username"
            maxLength={128}
            required
            value={username}
            onChange={(event) => setUsername(event.target.value)}
          />
          <label htmlFor="login-password">Password</label>
          <input
            id="login-password"
            type="password"
            autoComplete="current-password"
            maxLength={1024}
            required
            value={password}
            onChange={(event) => setPassword(event.target.value)}
          />
          {(error || initialError) && (
            <p className="login-error" role="alert">{error || initialError}</p>
          )}
          <button type="submit" disabled={busy || !username || !password}>
            {busy ? "Signing in…" : "Sign in"}
          </button>
        </form>
        <p className="login-note">Use your assigned student number or administrator username.</p>
      </section>
    </main>
  );
}

function App() {
  const [activeView, setActiveView] = useState(viewFromHash);
  const [studentId, setStudentId] = useState("1");
  const [authUser, setAuthUser] = useState(null);
  const [authChecked, setAuthChecked] = useState(false);
  const [authError, setAuthError] = useState("");
  const [refreshKey, setRefreshKey] = useState(0);
  const [searchQuery, setSearchQuery] = useState("");
  const [dashboard, setDashboard] = useState(null);
  const [loading, setLoading] = useState(true);
  const [loadError, setLoadError] = useState("");
  const [chatBusy, setChatBusy] = useState(false);
  const [chatMessages, setChatMessages] = useState([]);

  useEffect(() => {
    function syncView() {
      setActiveView(viewFromHash(authUser?.role));
      window.scrollTo({ top: 0, behavior: "auto" });
    }
    window.addEventListener("popstate", syncView);
    window.addEventListener("hashchange", syncView);
    return () => {
      window.removeEventListener("popstate", syncView);
      window.removeEventListener("hashchange", syncView);
    };
  }, [authUser]);

  useEffect(() => {
    if (authUser && activeView) {
      trackActivity({ type: "page_view", page: activeView });
    }
  }, [activeView, authUser]);

  useEffect(() => {
    let active = true;
    getCurrentUser()
      .then(({ user }) => {
        if (!active) return;
        setAuthUser(user);
        if (user.role === "student") {
          setStudentId(String(user.student_id));
        }
      })
      .catch((error) => {
        if (!active) return;
        if (error.status !== 401) {
          setAuthError(`Could not verify your session: ${error.message}`);
        }
      })
      .finally(() => {
        if (active) setAuthChecked(true);
      });

    return () => {
      active = false;
    };
  }, []);

  useEffect(() => {
    let active = true;
    if (!authUser) {
      setDashboard(null);
      setLoading(false);
      return () => {
        active = false;
      };
    }

    setLoading(true);
    setLoadError("");

    Promise.all([
      getStudent(studentId),
      getAttendance(studentId),
      getExamResults(studentId),
      getFees(studentId),
      getTimetable(studentId),
      getAnnouncements(),
    ])
      .then(([studentData, attendanceData, resultsData, feesData, timetableData, announcementData]) => {
        if (!active) return;
        setDashboard({
          student: studentData.student,
          attendance: attendanceData,
          results: resultsData.results,
          fees: feesData,
          timetable: timetableData.timetable,
          announcements: announcementData.announcements,
        });
      })
      .catch((error) => {
        if (!active) return;
        if (error.status === 401) {
          setAuthUser(null);
          setDashboard(null);
          setAuthError("Your session expired. Please sign in again.");
        } else {
          setLoadError(error.message);
        }
      })
      .finally(() => {
        if (active) setLoading(false);
      });

    return () => {
      active = false;
    };
  }, [authUser, studentId, refreshKey]);

  const student = dashboard?.student;
  const attendanceSummary = dashboard?.attendance?.summary;
  const averageScore =
    dashboard?.results?.length > 0
      ? Math.round(
          dashboard.results.reduce(
            (total, result) => total + (result.score / result.max_score) * 100,
            0,
          ) / dashboard.results.length,
        )
      : null;
  const nextClass = dashboard?.timetable?.[0];
  const attendanceRecords = dashboard?.attendance?.records ?? [];
  const totalAttendanceClasses =
    attendanceSummary?.total_classes ?? attendanceRecords.length;
  const attendanceCounts = attendanceRecords.reduce(
    (counts, record) => ({
      ...counts,
      [record.status]: (counts[record.status] ?? 0) + 1,
    }),
    {},
  );
  const attendancePercentage =
    totalAttendanceClasses > 0 && Number.isFinite(attendanceSummary?.percentage)
      ? attendanceSummary.percentage
      : 0;
  const formattedAttendancePercentage = `${attendancePercentage.toFixed(2)}%`;
  const attendanceRingPercentage = Math.min(Math.max(attendancePercentage, 0), 100);
  const totalFees =
    dashboard?.fees?.fees?.reduce((total, fee) => total + fee.amount, 0) ?? 0;
  const paidFees =
    dashboard?.fees?.fees
      ?.filter((fee) => fee.status === "paid")
      .reduce((total, fee) => total + fee.amount, 0) ?? 0;
  const paidFeePercentage =
    totalFees === 0 ? 0 : Math.round((paidFees / totalFees) * 100);
  const today = new Intl.DateTimeFormat("en-IN", {
    weekday: "long",
    day: "numeric",
    month: "long",
  }).format(new Date());

  async function handleLogin(username, password) {
    const { user } = await login(username, password);
    setAuthError("");
    setLoadError("");
    setDashboard(null);
    setChatMessages([]);
    setStudentId(user.role === "student" ? String(user.student_id) : "1");
    setAuthUser(user);
    navigateTo("home", true);
  }

  function navigateTo(view, replace = false) {
    if (view === "analytics" && authUser?.role !== "admin") {
      view = "home";
    }
    const nextHash = `#${view}`;
    if (window.location.hash !== nextHash) {
      window.history[replace ? "replaceState" : "pushState"](null, "", nextHash);
    }
    setActiveView(view);
    window.scrollTo({ top: 0, behavior: "smooth" });
  }

  async function handleLogout() {
    try {
      await logout();
      setDashboard(null);
      setChatMessages([]);
      setAuthUser(null);
      setAuthError("");
      navigateTo("home", true);
    } catch (error) {
      if (error.status === 401) {
        setAuthUser(null);
        setDashboard(null);
        setAuthError("");
        navigateTo("home", true);
      } else {
        setLoadError(`Could not sign out: ${error.message}`);
      }
    }
  }

  async function handleChangePassword(currentPassword, newPassword) {
    const response = await changePassword(currentPassword, newPassword);
    return response;
  }

  async function sendQuestion(text) {
    const trimmed = text.trim();
    if (!trimmed || chatBusy) return;
    setChatMessages((messages) => [...messages, { role: "student", text: trimmed }]);
    setChatBusy(true);
    try {
      const reply = await askStudentFaq(
        trimmed,
        chatMessages.slice(-6),
        authUser.role === "admin" ? studentId : undefined,
      );
      setChatMessages((messages) => [
        ...messages,
        { role: "assistant", text: reply.answer },
      ]);
    } catch (error) {
      if (error.status === 401) {
        setAuthUser(null);
        setDashboard(null);
        setAuthError("Your session expired. Please sign in again.");
        return;
      }
      setChatMessages((messages) => [
        ...messages,
        { role: "assistant", text: `I couldn't get an answer: ${error.message}` },
      ]);
    } finally {
      setChatBusy(false);
    }
  }

  function navigateSearch(event) {
    event.preventDefault();
    const query = searchQuery.toLowerCase();
    const target = query.includes("fee")
      ? "fees"
      : query.includes("attend")
        ? "attendance"
        : query.includes("exam") || query.includes("result") || query.includes("mark")
              ? "results"
              : query.includes("time") || query.includes("class") || query.includes("schedule")
                ? "timetable"
              : query.includes("announce") || query.includes("campus")
                ? "announcements"
              : query.includes("assistant") || query.includes("faq")
                ? "assistant"
                : query.includes("setting")
                  ? "settings"
                  : query.includes("profile") || query.includes("student")
                    ? "profile"
                    : "home";
    navigateTo(target);
  }

  if (!authChecked) {
    return (
      <main className="login-page" role="status">
        <div className="loading-panel"><span className="spinner" /><span>Checking your session…</span></div>
      </main>
    );
  }

  if (!authUser) {
    return <LoginPage onLogin={handleLogin} initialError={authError} />;
  }

  return (
    <div className="app-shell">
      <aside className="sidebar">
        <a className="brand" href="#home" aria-label="EduMind Nexus home" onClick={(event) => { event.preventDefault(); navigateTo("home"); }}>
          <span className="brand-mark">✦</span>
          <span className="brand-name">EduMind <b>Nexus</b><small>Learn · Plan · Excel</small></span>
        </a>

        <nav className="side-nav" aria-label="Main navigation">
          {navigation
            .filter((item) => !item.adminOnly || authUser?.role === "admin")
            .map((item) => (
            <a
              className={`nav-link${activeView === item.view ? " nav-link-active" : ""}`}
              href={item.href}
              key={item.label}
              aria-current={activeView === item.view ? "page" : undefined}
              onClick={(event) => { event.preventDefault(); navigateTo(item.view); }}
            >
              <Icon name={item.icon} size={19} />
              <span>{item.label}</span>
            </a>
          ))}
        </nav>

        <a className="sidebar-promo" href="#assistant" onClick={(event) => { event.preventDefault(); navigateTo("assistant"); }}>
          <strong>Dream Big.<br />Study Smart!</strong>
          <span>✦ &nbsp; Your next chapter starts here</span>
        </a>

        <div className="sidebar-footer">
          <span className="pulse-line">⌁</span>
          <span>EduMind Nexus</span>
          <span className="sidebar-footer-divider" />
          <span>Smarter learning</span>
        </div>
      </aside>

      <main className="main-content" id="overview">
        <header className="topbar">
          <form className="global-search" role="search" onSubmit={navigateSearch}>
            <Icon name="search" size={19} />
            <label className="visually-hidden" htmlFor="global-search-input">Search student dashboard</label>
            <input
              id="global-search-input"
              value={searchQuery}
              onChange={(event) => setSearchQuery(event.target.value)}
              placeholder="Search anything... (e.g. attendance, results, fees)"
            />
          </form>
          <div className="topbar-actions">
            <span className="today-label">{today}</span>
            <a className="notification-button" href="#announcements" aria-label="View announcements" onClick={(event) => { event.preventDefault(); navigateTo("announcements"); }}>
              <Icon name="bell" size={20} />
              {dashboard?.announcements?.length > 0 && <span className="notification-count">{dashboard.announcements.length}</span>}
            </a>
            {authUser.role === "admin" && (
              <>
                <label className="student-select-label" htmlFor="student-select">Select student</label>
                <select
                  id="student-select"
                  className="student-select"
                  value={studentId}
                  onChange={(event) => {
                    setStudentId(event.target.value);
                    setChatMessages([]);
                    trackActivity({ type: "action", page: "topbar", action: "select_student" });
                  }}
                >
                  <option value="1">Aarav Sharma</option>
                  <option value="2">Meera Patel</option>
                  <option value="3">Rahul Kumar</option>
                  <option value="4">Priya Sharma</option>
                  <option value="5">Aman Singh</option>
                  <option value="6">Neha Verma</option>
                  <option value="7">Rohit Gupta</option>
                </select>
              </>
            )}
            <button type="button" className="top-profile top-profile-button" onClick={() => navigateTo("profile")} aria-label={authUser.role === "admin" ? "Open selected student profile" : "Open student profile"}>
              <span className="top-profile-avatar">{initials(student?.full_name) || "ED"}</span>
              <span className="top-profile-copy">
                <strong>{authUser.role === "admin" ? authUser.username : student?.full_name || "Student"}</strong>
                <small>{authUser.role === "admin" ? "Administrator" : student?.department || "Student portal"}</small>
              </span>
            </button>
            <button type="button" className="logout-button" onClick={handleLogout}>Log out</button>
          </div>
        </header>

        <div className="page-content">
          {loadError && (
            <div className="error-banner" role="alert">
              <div>
                <strong>Couldn't load your dashboard</strong>
                <span>{loadError}. Check that the EduMind API is running on port 8080.</span>
              </div>
              <button type="button" onClick={() => setRefreshKey((key) => key + 1)}>
                Try again
              </button>
            </div>
          )}

          {loading && !dashboard ? (
            <div className="loading-panel" role="status">
              <span className="spinner" />
              <span>Connecting to your student space…</span>
            </div>
          ) : dashboard ? activeView === "home" ? (
            <>
              <section className="welcome-banner">
                <div className="welcome-copy">
                  <p className="eyebrow">YOUR CAMPUS, AT A GLANCE</p>
                  <h1>Good {new Date().getHours() >= 17 ? "Evening" : new Date().getHours() >= 12 ? "Afternoon" : "Morning"}, <span>{student.full_name}!</span> <b>👋</b></h1>
                  <p>Your smart academic companion for a brighter future.</p>
                </div>
                <div className="welcome-quote">“Learn Today...<br />Lead Tomorrow”<span>⌁</span></div>
                <div className="campus-art" aria-hidden="true">
                  <span className="campus-orb" />
                  <span className="campus-building campus-building-one" />
                  <span className="campus-building campus-building-two" />
                  <span className="campus-building campus-building-three" />
                  <span className="campus-ground" />
                </div>
              </section>

              <section className="dashboard-grid" aria-label="Student dashboard">
                <div className="dashboard-column left-column">
                  <article className="panel student-panel" id="student-info">
                    <CardHeading
                      title="Student Overview"
                      action={<button className="text-action" type="button" onClick={() => navigateTo("student-info")}>View details <Icon name="arrowRight" size={13} /></button>}
                    />
                    <div className="student-overview">
                      <div className="student-avatar">{initials(student.full_name)}</div>
                      <div className="student-details">
                        <strong>{student.full_name}</strong>
                        <dl>
                          <div><dt>Roll No.</dt><dd>{student.student_number}</dd></div>
                          <div><dt>Course</dt><dd>{student.department}</dd></div>
                          <div><dt>Year</dt><dd>{student.year}{student.year === 1 ? "st" : student.year === 2 ? "nd" : student.year === 3 ? "rd" : "th"} Year</dd></div>
                          <div><dt>Email</dt><dd>{student.email}</dd></div>
                          <div><dt>Phone</dt><dd>{student.phone}</dd></div>
                        </dl>
                      </div>
                    </div>
                  </article>

                  <article className="panel quick-stats-panel">
                    <CardHeading title="Quick Stats" />
                    <div className="quick-stats">
                      <div className="quick-stat quick-stat-blue">
                        <span className="quick-stat-icon"><Icon name="user" size={20} /></span>
                        <span>Classes</span>
                        <strong>{attendanceSummary?.total_classes ?? 0}</strong>
                      </div>
                      <div className="quick-stat quick-stat-green">
                        <span className="quick-stat-icon"><Icon name="calendar" size={20} /></span>
                        <span>Attendance</span>
                        <strong className="attendance-quick-value">{formattedAttendancePercentage}</strong>
                      </div>
                      <div className="quick-stat quick-stat-pink">
                        <span className="quick-stat-icon"><Icon name="wallet" size={20} /></span>
                        <span>Pending Fees</span>
                        <strong>{formatCurrency(dashboard.fees.pending_amount)}</strong>
                      </div>
                    </div>
                  </article>

                  <article className="panel results-panel" id="courses">
                    <CardHeading
                      title="Recent Exam Results"
                      action={<button className="text-action" type="button" onClick={() => navigateTo("results")}>View all <Icon name="arrowRight" size={13} /></button>}
                    />
                    {dashboard.results.length ? (
                      <div className="table-wrap">
                        <table>
                          <thead>
                            <tr><th>Subject</th><th>Marks</th><th>Grade</th><th>Status</th></tr>
                          </thead>
                          <tbody>
                            {dashboard.results.slice(0, 4).map((result) => {
                              const percentage = (result.score / result.max_score) * 100;
                              const grade = percentage >= 90 ? "A+" : percentage >= 80 ? "A" : percentage >= 70 ? "B+" : percentage >= 60 ? "B" : "C";
                              return (
                                <tr key={result.id}>
                                  <td><span className="course-name">{result.course_name}</span><small>{result.exam_name}</small></td>
                                  <td>{result.score} / {result.max_score}</td>
                                  <td>{grade}</td>
                                  <td><span className="pass-pill">{percentage >= 40 ? "Pass" : "Review"}</span></td>
                                </tr>
                              );
                            })}
                          </tbody>
                        </table>
                      </div>
                    ) : <EmptyState>No exam results have been recorded yet.</EmptyState>}
                  </article>

                  <article className="panel timetable-panel" id="timetable">
                    <CardHeading
                      title="Time Table"
                      action={<button className="text-action" type="button" onClick={() => navigateTo("timetable")}>Full timetable <Icon name="arrowRight" size={13} /></button>}
                    />
                    {dashboard.timetable.length ? (
                      <div className="table-wrap">
                        <table className="timetable-table">
                          <thead><tr><th>Day</th><th>Time</th><th>Class</th><th>Room</th></tr></thead>
                          <tbody>
                            {dashboard.timetable.slice(0, 4).map((item) => (
                              <tr key={item.id}>
                                <td>{item.day_of_week}</td>
                                <td>{item.start_time}–{item.end_time}</td>
                                <td>{item.course_name}</td>
                                <td>{item.room}</td>
                              </tr>
                            ))}
                          </tbody>
                        </table>
                      </div>
                    ) : <EmptyState>No classes are scheduled for your department and year.</EmptyState>}
                  </article>
                </div>

                <ChatInterface student={student} messages={chatMessages} busy={chatBusy} onAsk={sendQuestion} Icon={Icon} />

                <div className="dashboard-column right-column">
                  <article className="panel attendance-panel" id="attendance">
                    <CardHeading
                      title="Attendance Overview"
                      action={<button className="text-action" type="button" onClick={() => navigateTo("attendance")}>View details <Icon name="arrowRight" size={13} /></button>}
                    />
                    <div className="attendance-content">
                      <div
                        className="attendance-ring"
                        style={{ "--attendance": `${attendanceRingPercentage}%` }}
                        role="img"
                        aria-label={`${formattedAttendancePercentage} attendance`}
                      >
                        <div><strong>{formattedAttendancePercentage}</strong><span>Attendance</span></div>
                      </div>
                      <div className="attendance-legend">
                        <div><span className="legend-dot present-dot" /><span>Present classes</span><strong>{attendanceCounts.present ?? 0}</strong></div>
                        <div><span className="legend-dot absent-dot" /><span>Absent classes</span><strong>{attendanceCounts.absent ?? 0}</strong></div>
                        <div><span className="legend-dot late-dot" /><span>Late classes</span><strong>{attendanceCounts.late ?? 0}</strong></div>
                        <div><span className="legend-dot total-dot" /><span>Total classes</span><strong>{totalAttendanceClasses}</strong></div>
                      </div>
                    </div>
                  </article>

                  <article className="panel fee-panel" id="fees">
                    <CardHeading
                      title="Fee Overview"
                      action={<button className="text-action" type="button" onClick={() => navigateTo("fees")}>View details <Icon name="arrowRight" size={13} /></button>}
                    />
                    <div className="fee-content">
                      <div
                        className="fee-ring"
                        style={{ "--paid": `${paidFeePercentage}%` }}
                        role="img"
                        aria-label={`${formatCurrency(dashboard.fees.pending_amount)} pending`}
                      >
                        <div><strong>{formatCurrency(dashboard.fees.pending_amount)}</strong><span>Pending</span></div>
                      </div>
                      <div className="fee-breakdown">
                        <div><span>Total Fee</span><strong>{formatCurrency(totalFees)}</strong></div>
                        <div><span>Paid</span><strong>{formatCurrency(paidFees)}</strong></div>
                        <div className="fee-progress"><span style={{ width: `${paidFeePercentage}%` }} /></div>
                        <div><span>Pending</span><strong>{formatCurrency(dashboard.fees.pending_amount)}</strong></div>
                        <div className="fee-progress pending-progress"><span style={{ width: `${100 - paidFeePercentage}%` }} /></div>
                      </div>
                    </div>
                    <div className="fee-records">
                      {dashboard.fees.fees.slice(0, 2).map((fee) => (
                        <div key={fee.id}>
                          <span>{fee.description}</span>
                          <strong>{formatCurrency(fee.amount)}</strong>
                          <small className={fee.status === "paid" ? "paid-label" : "pending-label"}>{fee.status}</small>
                        </div>
                      ))}
                    </div>
                  </article>

                  <article className="panel announcement-panel" id="announcements">
                    <CardHeading
                      title="Latest Announcements"
                      action={<button className="text-action" type="button" onClick={() => navigateTo("announcements")}>View all <Icon name="arrowRight" size={13} /></button>}
                    />
                    {dashboard.announcements.length ? (
                      <div className="announcement-list">
                        {dashboard.announcements.slice(0, 3).map((announcement, index) => (
                          <div className="announcement-item" key={announcement.id}>
                            <span className={`announcement-dot announcement-dot-${index % 3}`} />
                            <div className="announcement-copy">
                              <strong>{announcement.title}</strong>
                              <p>{announcement.message}</p>
                              <span>{formatDate(announcement.published_at, { day: "2-digit", month: "short", year: "numeric" })}</span>
                            </div>
                          </div>
                        ))}
                      </div>
                    ) : <EmptyState>No campus updates right now.</EmptyState>}
                  </article>
                </div>
              </section>

              <footer className="page-footer">
                <span>⌁ &nbsp; EduMind Nexus <i /> Smarter Education. A Brighter Future.</span>
                <span>Made with <b>♥</b> for Students</span>
              </footer>
            </>
          ) : (
            <DashboardViews
              view={activeView}
              dashboard={dashboard}
              authUser={authUser}
              attendancePercentage={attendancePercentage}
              formattedAttendancePercentage={formattedAttendancePercentage}
              attendanceCounts={attendanceCounts}
              totalAttendanceClasses={totalAttendanceClasses}
              totalFees={totalFees}
              paidFees={paidFees}
              onNavigate={navigateTo}
              onLogout={handleLogout}
              onChangePassword={handleChangePassword}
              chatMessages={chatMessages}
              chatBusy={chatBusy}
              onAsk={sendQuestion}
              Icon={Icon}
            />
          ) : !loadError ? (
            <div className="loading-panel"><span className="spinner" /><span>Loading your student space…</span></div>
          ) : null}
        </div>
      </main>
    </div>
  );
}

export default App;
