import React, { useEffect, useRef, useState } from "react";
import { getAdminAnalytics } from "./edumindApi.js";

const viewTitles = {
  "student-info": "Student Information",
  attendance: "Attendance Details",
  results: "Exam Results",
  fees: "Fee Management",
  timetable: "Weekly Timetable",
  announcements: "Announcements",
  assistant: "AI Assistant",
  analytics: "Usage & Activity Analytics",
  settings: "Settings",
  profile: "Student Profile",
};

function currency(value = 0) {
  return new Intl.NumberFormat("en-IN", {
    style: "currency",
    currency: "INR",
    maximumFractionDigits: 0,
  }).format(Number(value) || 0);
}

function dateLabel(value, options = { day: "2-digit", month: "short", year: "numeric" }) {
  if (!value) return "Not available";
  const date = new Date(value);
  return Number.isNaN(date.getTime())
    ? value
    : new Intl.DateTimeFormat("en-IN", options).format(date);
}

function DetailHeader({ title, description, onNavigate }) {
  return (
    <header className="detail-header">
      <div className="detail-breadcrumb">
        <button type="button" onClick={() => onNavigate("home")}>Home</button>
        <span aria-hidden="true">/</span>
        <span>{title}</span>
      </div>
      <h1>{title}</h1>
      <p>{description}</p>
      <button className="back-home-button" type="button" onClick={() => onNavigate("home")}>
        <span aria-hidden="true">←</span> Back to Dashboard
      </button>
    </header>
  );
}

function MetricCard({ label, value, detail, tone = "cyan" }) {
  return (
    <article className={`panel detail-metric detail-metric-${tone}`}>
      <span>{label}</span>
      <strong>{value}</strong>
      {detail && <small>{detail}</small>}
    </article>
  );
}

function DataTable({ columns, rows, emptyMessage }) {
  if (!rows.length) return <p className="empty-state">{emptyMessage}</p>;
  return (
    <div className="table-wrap detail-table-wrap">
      <table className="detail-table">
        <thead><tr>{columns.map((column) => <th key={column}>{column}</th>)}</tr></thead>
        <tbody>
          {rows.map((row, index) => <tr key={row.key ?? index}>{row.cells.map((cell, cellIndex) => <td key={cellIndex}>{cell}</td>)}</tr>)}
        </tbody>
      </table>
    </div>
  );
}

function Panel({ title, children, className = "" }) {
  return (
    <section className={`panel detail-panel ${className}`}>
      <div className="detail-panel-heading"><h2>{title}</h2></div>
      {children}
    </section>
  );
}

function StudentFields({ student }) {
  const fields = [
    ["Full name", student?.full_name],
    ["Roll number", student?.student_number],
    ["Department / course", student?.department],
    ["Year", student?.year == null ? null : `${student.year}`],
    ["Semester", null],
    ["Email", student?.email],
    ["Phone", student?.phone],
  ];
  return (
    <dl className="detail-fields">
      {fields.map(([label, value]) => (
        <div key={label}>
          <dt>{label}</dt>
          <dd>{value ?? <span className="not-recorded">Not available in student records</span>}</dd>
        </div>
      ))}
    </dl>
  );
}

function ChangePasswordForm({ onChangePassword }) {
  const [currentPassword, setCurrentPassword] = useState("");
  const [newPassword, setNewPassword] = useState("");
  const [confirmPassword, setConfirmPassword] = useState("");
  const [showPasswords, setShowPasswords] = useState(false);
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState("");
  const [success, setSuccess] = useState("");

  function cancel() {
    setCurrentPassword("");
    setNewPassword("");
    setConfirmPassword("");
    setError("");
    setSuccess("");
    setShowPasswords(false);
  }

  async function submit(event) {
    event.preventDefault();
    setError("");
    setSuccess("");
    if (!currentPassword) {
      setError("Enter your current password.");
      return;
    }
    if (!newPassword) {
      setError("Enter a new password.");
      return;
    }
    if (newPassword.length < 8) {
      setError("Your new password must be at least 8 characters.");
      return;
    }
    if (newPassword !== confirmPassword) {
      setError("The new password and confirmation do not match.");
      return;
    }
    if (newPassword === currentPassword) {
      setError("Choose a new password that is different from your current password.");
      return;
    }

    setBusy(true);
    try {
      const result = await onChangePassword(currentPassword, newPassword);
      setCurrentPassword("");
      setNewPassword("");
      setConfirmPassword("");
      setShowPasswords(false);
      setSuccess(`${result.message}. Other active sessions have been signed out; this session remains active.`);
    } catch (requestError) {
      setError(requestError.message || "Could not change your password. Please try again.");
    } finally {
      setBusy(false);
    }
  }

  const fields = [
    { id: "current-password", label: "Current Password", value: currentPassword, setValue: setCurrentPassword, autocomplete: "current-password" },
    { id: "new-password", label: "New Password", value: newPassword, setValue: setNewPassword, autocomplete: "new-password" },
    { id: "confirm-password", label: "Confirm New Password", value: confirmPassword, setValue: setConfirmPassword, autocomplete: "new-password" },
  ];

  return (
    <Panel title="Change Password" className="change-password-panel">
      <p className="password-intro">Update the password for your signed-in account. Other active sessions will be revoked after a successful change.</p>
      <form className="password-change-form" onSubmit={submit} noValidate>
        {fields.map((field) => (
          <label className="password-field" htmlFor={field.id} key={field.id}>
            <span>{field.label}</span>
            <input
              id={field.id}
              type={showPasswords ? "text" : "password"}
              autoComplete={field.autocomplete}
              value={field.value}
              onChange={(event) => {
                field.setValue(event.target.value);
                setError("");
                setSuccess("");
              }}
              maxLength={1024}
              disabled={busy}
            />
          </label>
        ))}
        <label className="password-visibility">
          <input type="checkbox" checked={showPasswords} onChange={(event) => setShowPasswords(event.target.checked)} disabled={busy} />
          <span>Show passwords</span>
        </label>
        <ul className="password-requirements">
          <li>New password must contain at least 8 characters.</li>
          <li>New password must differ from your current password.</li>
          <li>Confirmation must match the new password.</li>
        </ul>
        {error && <p className="password-message password-error" role="alert">{error}</p>}
        {success && <p className="password-message password-success" role="status">{success}</p>}
        <div className="password-actions">
          <button type="submit" className="password-submit" disabled={busy}>
            {busy ? "Changing password…" : "Change Password"}
          </button>
          <button type="button" className="password-cancel" onClick={cancel} disabled={busy}>Cancel</button>
        </div>
      </form>
    </Panel>
  );
}

function ChatInterface({ student, messages, busy, onAsk, Icon, fullPage = false }) {
  const [question, setQuestion] = useState("");
  const messagesRef = useRef(null);
  useEffect(() => {
    if (messagesRef.current) messagesRef.current.scrollTop = messagesRef.current.scrollHeight;
  }, [messages, busy]);
  const starterQuestions = [
    ["Attendance", "What is my attendance percentage?"],
    ["Timetable", "What is my timetable today?"],
    ["HOD Contact", "Who is the HOD of CSE?"],
    ["Campus notices", "Where can I read campus announcements?"],
  ];
  const suggestions = [
    ["Attendance", "What is my attendance percentage?"],
    ["Am I detained?", "Am I detained?"],
    ["Pending fees", "How much is my pending fee?"],
    ["Exam marks", "What are my exam results?"],
    ["HOD CSE", "Who is the HOD of CSE?"],
    ["IT Teachers", "Who are the teachers in Information Technology?"],
    ["Class schedule", "What is my timetable today?"],
    ["Library hours", "What are the library hours?"],
  ];
  function submit(event, text = question) {
    event?.preventDefault();
    if (!text.trim() || busy) return;
    onAsk(text);
    setQuestion("");
  }

  return (
    <article className={`panel assistant-panel${fullPage ? " assistant-panel-detail" : ""}`}>
      <div className="assistant-heading">
        <div className="assistant-avatar"><Icon name="sparkle" size={23} /></div>
        <div className="assistant-title">
          <h2>EduMind Assistant</h2>
          <p>Answers use your authorized student records and saved campus FAQs.</p>
        </div>
        <span className="assistant-online"><span /> Online</span>
      </div>
      <div ref={messagesRef} className="chat-messages" aria-live="polite">
        <div className="chat-entry assistant-entry">
          <div className="chat-avatar"><Icon name="sparkle" size={17} /></div>
          <div className="chat-content">
            <div className="chat-bubble assistant-bubble">
              Hello {student?.full_name?.split(" ")[0] || "there"}! How can I help you today?
            </div>
            <span className="message-time">EduMind Assistant</span>
          </div>
        </div>
        {messages.length === 0 && (
          <div className="chat-starter">
            <p>Choose a suggested question to get started:</p>
            {starterQuestions.map(([label, prompt]) => (
              <button type="button" className="chat-starter-button" key={label} disabled={busy} onClick={(event) => submit(event, prompt)}>
                <span>{label}</span><Icon name="arrowRight" size={14} />
              </button>
            ))}
          </div>
        )}
        {messages.map((message, index) => (
          <div className={`chat-entry ${message.role === "student" ? "student-entry" : "assistant-entry"}`} key={`${message.role}-${index}`}>
            {message.role === "assistant" && <div className="chat-avatar"><Icon name="sparkle" size={17} /></div>}
            <div className="chat-content">
              <div className={`chat-bubble ${message.role === "student" ? "student-bubble" : "assistant-bubble"}`}>{message.text}</div>
              <span className="message-time">{message.role === "student" ? "You" : "EduMind Assistant"}</span>
            </div>
            {message.role === "student" && <div className="chat-avatar student-chat-avatar">{student?.full_name?.slice(0, 1) || "S"}</div>}
          </div>
        ))}
        {busy && <div className="chat-bubble assistant-bubble typing">Finding an answer…</div>}
      </div>
      <div className="suggestion-row">
        {suggestions.map(([label, prompt]) => (
          <button type="button" className="suggestion-chip" key={label} disabled={busy} onClick={(event) => submit(event, prompt)}>{label}</button>
        ))}
      </div>
      <form className="chat-form" onSubmit={(event) => submit(event)}>
        <label className="visually-hidden" htmlFor={fullPage ? "detail-chat-question" : "home-chat-question"}>Ask EduMind a question</label>
        <input
          id={fullPage ? "detail-chat-question" : "home-chat-question"}
          value={question}
          onChange={(event) => setQuestion(event.target.value)}
          placeholder="Type your question..."
          disabled={busy}
          autoComplete="off"
          autoCorrect="off"
          autoCapitalize="off"
          spellCheck="false"
        />
        <button type="submit" aria-label="Send question" disabled={!question.trim() || busy}><Icon name="send" size={18} /></button>
      </form>
      <p className="demo-note">Student-data and rule-based FAQ assistant · Chat history lasts for this signed-in session.</p>
    </article>
  );
}

function formatDuration(seconds = 0) {
  const secs = Math.max(0, Math.round(Number(seconds) || 0));
  if (secs === 0) return "< 1m";
  const m = Math.floor(secs / 60);
  const s = secs % 60;
  if (m === 0) return `${s}s`;
  return `${m}m ${s}s`;
}

function AdminAnalyticsView({ authUser, onNavigate, Icon }) {
  const [data, setData] = useState(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState("");
  const [periodTab, setPeriodTab] = useState("daily");
  const [refreshKey, setRefreshKey] = useState(0);

  useEffect(() => {
    let active = true;
    setLoading(true);
    setError("");
    getAdminAnalytics()
      .then((res) => {
        if (active) {
          setData(res);
          setLoading(false);
        }
      })
      .catch((err) => {
        if (active) {
          setError(err.message || "Failed to load analytics");
          setLoading(false);
        }
      });
    return () => {
      active = false;
    };
  }, [refreshKey]);

  if (authUser.role !== "admin") {
    return (
      <Panel title="Access Restricted">
        <p className="detail-note">Analytics and system telemetry are strictly restricted to administrators.</p>
        <button className="back-home-button" type="button" onClick={() => onNavigate("home")}>
          ← Back to Dashboard
        </button>
      </Panel>
    );
  }

  const summary = data?.summary || {};
  const mostVisited = data?.most_visited_pages || [];
  const daily = data?.daily_summaries || [];
  const weekly = data?.weekly_summaries || [];
  const monthly = data?.monthly_summaries || [];
  const recent = data?.recent_activities || [];

  return (
    <div className="analytics-content">
      <div className="analytics-actions-bar">
        <span className="analytics-live-indicator">● Real-time telemetry</span>
        <button
          type="button"
          className="analytics-refresh-button"
          onClick={() => setRefreshKey((k) => k + 1)}
          disabled={loading}
        >
          {Icon && <Icon name="refresh" size={15} />}
          <span>{loading ? "Refreshing…" : "Refresh Analytics"}</span>
        </button>
      </div>

      {error && (
        <div className="error-banner" role="alert">
          <div>
            <strong>Analytics Error</strong>
            <span>{error}</span>
          </div>
          <button type="button" onClick={() => setRefreshKey((k) => k + 1)}>Retry</button>
        </div>
      )}

      {loading && !data ? (
        <div className="loading-panel"><span className="spinner" /><span>Computing usage metrics…</span></div>
      ) : (
        <>
          <div className="detail-metrics analytics-metrics-grid">
            <MetricCard
              label="Registered Users"
              value={summary.total_users ?? 0}
              detail={`${summary.total_students ?? 0} students · ${summary.total_admins ?? 0} admin`}
              tone="blue"
            />
            <MetricCard
              label="Active Users"
              value={`${summary.active_now ?? 0} Now`}
              detail={`${summary.active_today ?? 0} active today`}
              tone="green"
            />
            <MetricCard
              label="Login Sessions"
              value={summary.total_sessions ?? 0}
              detail="Total authenticated sessions"
              tone="purple"
            />
            <MetricCard
              label="Avg Session Duration"
              value={formatDuration(summary.avg_session_duration_seconds)}
              detail="Active interaction time"
              tone="cyan"
            />
            <MetricCard
              label="Chatbot Queries"
              value={summary.total_chat_queries ?? 0}
              detail="Questions asked by students"
              tone="pink"
            />
            <MetricCard
              label="Total Page Views"
              value={summary.total_page_views ?? 0}
              detail="Deduplicated page views"
              tone="blue"
            />
          </div>

          <div className="detail-grid">
            <Panel title="Most Visited Dashboard Views">
              {mostVisited.length ? (
                <div className="analytics-pages-list">
                  {mostVisited.map((item) => (
                    <div className="analytics-page-row" key={item.page}>
                      <div className="analytics-page-info">
                        <strong className="analytics-page-name">{item.page}</strong>
                        <span className="analytics-page-count">{item.count} views ({item.percentage}%)</span>
                      </div>
                      <div className="analytics-bar-track">
                        <div
                          className="analytics-bar-fill"
                          style={{ width: `${Math.min(100, item.percentage)}%` }}
                        />
                      </div>
                    </div>
                  ))}
                </div>
              ) : (
                <p className="empty-state">No page visit activity recorded yet.</p>
              )}
            </Panel>

            <Panel title="Privacy & Security Guarantees">
              <div className="analytics-guarantees">
                <div className="guarantee-item">
                  <span className="guarantee-bullet">🔒</span>
                  <div>
                    <strong>No Passwords or Hashes</strong>
                    <p>Authentication credentials and session tokens are strictly excluded from telemetry tables.</p>
                  </div>
                </div>
                <div className="guarantee-item">
                  <span className="guarantee-bullet">💬</span>
                  <div>
                    <strong>Chatbot Privacy Protection</strong>
                    <p>Only query counts and timestamps are logged. The text of user queries and bot responses is never stored in analytics.</p>
                  </div>
                </div>
                <div className="guarantee-item">
                  <span className="guarantee-bullet">🛡️</span>
                  <div>
                    <strong>Role-Based Access Control</strong>
                    <p>Telemetry endpoints enforce HTTP 403 Forbidden on non-admin accounts. Students cannot query system or peer telemetry.</p>
                  </div>
                </div>
                <div className="guarantee-item">
                  <span className="guarantee-bullet">⏱️</span>
                  <div>
                    <strong>Idle-Aware Duration</strong>
                    <p>Session durations exclude idle disconnect periods and automatically cap at the last confirmed user interaction.</p>
                  </div>
                </div>
              </div>
            </Panel>
          </div>

          <Panel title="Activity Summaries">
            <div className="analytics-tabs">
              <button
                type="button"
                className={`analytics-tab${periodTab === "daily" ? " analytics-tab-active" : ""}`}
                onClick={() => setPeriodTab("daily")}
              >
                Daily Usage ({daily.length})
              </button>
              <button
                type="button"
                className={`analytics-tab${periodTab === "weekly" ? " analytics-tab-active" : ""}`}
                onClick={() => setPeriodTab("weekly")}
              >
                Weekly Usage ({weekly.length})
              </button>
              <button
                type="button"
                className={`analytics-tab${periodTab === "monthly" ? " analytics-tab-active" : ""}`}
                onClick={() => setPeriodTab("monthly")}
              >
                Monthly Usage ({monthly.length})
              </button>
            </div>

            {periodTab === "daily" && (
              <DataTable
                columns={["Date", "Active Users", "Sessions", "Page Views", "Chat Queries", "Avg Duration"]}
                rows={daily.map((d) => ({
                  key: d.summary_date,
                  cells: [
                    d.summary_date,
                    <strong>{d.total_active_users}</strong>,
                    d.total_sessions,
                    d.total_page_views,
                    d.total_chat_queries,
                    formatDuration(d.avg_duration_seconds),
                  ],
                }))}
                emptyMessage="No daily usage summaries recorded yet."
              />
            )}

            {periodTab === "weekly" && (
              <DataTable
                columns={["Week", "Active Users", "Page Views", "Chat Queries"]}
                rows={weekly.map((w) => ({
                  key: w.period,
                  cells: [
                    w.period,
                    <strong>{w.total_active_users}</strong>,
                    w.total_page_views,
                    w.total_chat_queries,
                  ],
                }))}
                emptyMessage="No weekly usage summaries recorded yet."
              />
            )}

            {periodTab === "monthly" && (
              <DataTable
                columns={["Month", "Active Users", "Page Views", "Chat Queries"]}
                rows={monthly.map((m) => ({
                  key: m.period,
                  cells: [
                    m.period,
                    <strong>{m.total_active_users}</strong>,
                    m.total_page_views,
                    m.total_chat_queries,
                  ],
                }))}
                emptyMessage="No monthly usage summaries recorded yet."
              />
            )}
          </Panel>

          <Panel title="Recent Activity Audit Feed">
            <DataTable
              columns={["Timestamp", "User", "Role", "Event Type", "View / Resource", "Action"]}
              rows={recent.map((r) => {
                const timeStr = r.created_at
                  ? new Intl.DateTimeFormat("en-IN", {
                      day: "2-digit",
                      month: "short",
                      hour: "2-digit",
                      minute: "2-digit",
                      second: "2-digit",
                    }).format(new Date(r.created_at * 1000))
                  : "–";
                const typeClass =
                  r.activity_type === "login"
                    ? "status-present"
                    : r.activity_type === "logout"
                    ? "status-absent"
                    : r.activity_type === "chat_query"
                    ? "status-late"
                    : "status-normal";
                return {
                  key: r.id,
                  cells: [
                    <span className="audit-time" key="time">{timeStr}</span>,
                    <strong key="user">{r.username}</strong>,
                    <span className={`status-pill ${r.role === "admin" ? "status-present" : "status-normal"}`} key="role">{r.role}</span>,
                    <span className={`status-pill ${typeClass}`} key="type">{r.activity_type}</span>,
                    <span key="page">{r.page || "–"}</span>,
                    <span key="action">{r.action_name || "–"}</span>,
                  ],
                };
              })}
              emptyMessage="No recent activities recorded yet."
            />
          </Panel>
        </>
      )}
    </div>
  );
}

export default function DashboardViews({
  view,
  dashboard,
  authUser,
  attendancePercentage,
  formattedAttendancePercentage,
  attendanceCounts,
  totalAttendanceClasses,
  totalFees,
  paidFees,
  onNavigate,
  onLogout,
  onChangePassword,
  chatMessages,
  chatBusy,
  onAsk,
  Icon,
}) {
  const [announcementSearch, setAnnouncementSearch] = useState("");
  const [announcementCategory, setAnnouncementCategory] = useState("all");
  const student = dashboard.student;
  const records = dashboard.attendance?.records ?? [];
  const results = dashboard.results ?? [];
  const fees = dashboard.fees?.fees ?? [];
  const timetable = dashboard.timetable ?? [];
  const announcements = dashboard.announcements ?? [];
  const announcementMatches = announcements.filter((item) => {
    const matchesText = `${item.title} ${item.message}`.toLowerCase().includes(announcementSearch.toLowerCase());
    const matchesCategory = announcementCategory === "all" || announcementCategory === "uncategorized";
    return matchesText && matchesCategory;
  });
  const todayName = new Intl.DateTimeFormat("en-US", { weekday: "long" }).format(new Date());
  const resultTotal = results.reduce((sum, item) => sum + (Number(item.max_score) || 0), 0);
  const resultScore = results.reduce((sum, item) => sum + (Number(item.score) || 0), 0);
  const overallResult = resultTotal ? (resultScore / resultTotal) * 100 : 0;
  const pendingFees = Number(dashboard.fees?.pending_amount) || 0;
  const yearLabel = student.year == null ? "Not available" : `Year ${student.year}`;

  let title = viewTitles[view] ?? viewTitles["student-info"];
  let description = "Detailed information from the existing EduMind student services.";
  if (view === "student-info") description = "Academic and contact details available in the student records.";
  if (view === "attendance") description = "Attendance summary, subject breakdown, and dated class records.";
  if (view === "results") description = "Recorded examinations, marks, grades, and score trends.";
  if (view === "fees") description = "Recorded fee items, current balances, and due-date status. Payments are not processed here.";
  if (view === "timetable") description = "The complete weekly schedule available for this student's department and year.";
  if (view === "announcements") description = "Search published campus announcements from the existing notice records.";
  if (view === "assistant") description = "Ask about your attendance, timetable, results, fees, profile, announcements, or campus FAQs.";
  if (view === "settings") description = "Account controls and preferences supported by this local project.";
  if (view === "profile") description = "Student details and summaries available to the signed-in account.";
  if (view === "analytics") description = "Live overview of system telemetry, user engagement, and audit activity.";

  return (
    <div className="detail-view">
      <DetailHeader title={title} description={description} onNavigate={onNavigate} />

      {view === "student-info" && (
        <div className="detail-grid">
          <Panel title="Student record" className="student-record-panel">
            <div className="profile-identity">
              <div className="student-avatar detail-avatar">{student.full_name?.split(/\s+/).filter(Boolean).slice(0, 2).map((part) => part[0]).join("").toUpperCase()}</div>
              <div><h2>{student.full_name}</h2><p>{student.student_number} · {student.department}</p><small>Profile photo is not stored in the current database.</small></div>
            </div>
            <StudentFields student={student} />
          </Panel>
          <Panel title="Academic information">
            <div className="detail-stat-list">
              <div><span>Department / course</span><strong>{student.department || "Not available"}</strong></div>
              <div><span>Academic year</span><strong>{yearLabel}</strong></div>
              <div><span>Semester</span><strong className="not-recorded">Not stored in the current student record</strong></div>
              <div><span>Enrolled subjects</span><strong>{new Set(records.map((record) => record.course_name)).size || results.length}</strong></div>
            </div>
          </Panel>
        </div>
      )}

      {view === "attendance" && (
        <>
          <div className="detail-metrics attendance-detail-metrics">
            <MetricCard label="Attendance" value={formattedAttendancePercentage} detail="Recorded class attendance" tone="green" />
            <MetricCard label="Total classes" value={totalAttendanceClasses} detail="From attendance records" tone="blue" />
            <MetricCard label="Present" value={attendanceCounts.present ?? 0} tone="green" />
            <MetricCard label="Absent" value={attendanceCounts.absent ?? 0} tone="purple" />
            <MetricCard label="Late" value={attendanceCounts.late ?? 0} tone="cyan" />
          </div>
          <div className="detail-grid">
            <Panel title="Attendance progress">
              <div className="detail-progress-track" role="img" aria-label={`${formattedAttendancePercentage} attendance`}>
                <span style={{ width: `${Math.min(Math.max(attendancePercentage, 0), 100)}%` }} />
              </div>
              <div className="detail-progress-caption"><strong>{formattedAttendancePercentage}</strong><span>Present attendance</span></div>
              <p className="detail-note">The database does not contain a required attendance threshold, so required-to-attend or safe-to-miss lecture counts cannot be calculated.</p>
            </Panel>
            <Panel title="Subject-wise attendance">
              {(() => {
                const subjects = Object.values(records.reduce((grouped, record) => {
                  const key = record.course_code || record.course_name;
                  const current = grouped[key] ?? { name: record.course_name, code: record.course_code, total: 0, present: 0, absent: 0, late: 0 };
                  current.total += 1;
                  current[record.status] = (current[record.status] ?? 0) + 1;
                  grouped[key] = current;
                  return grouped;
                }, {}));
                return subjects.length ? (
                  <div className="subject-attendance-list">
                    {subjects.map((subject) => {
                      const percentage = subject.total ? (subject.present / subject.total) * 100 : 0;
                      return <div className="subject-attendance-item" key={subject.code || subject.name}>
                        <div><strong>{subject.name}</strong><span>{subject.code} · {subject.present}/{subject.total} present</span></div>
                        <strong>{percentage.toFixed(2)}%</strong>
                        <div className="detail-progress-track"><span style={{ width: `${percentage}%` }} /></div>
                      </div>;
                    })}
                  </div>
                ) : <p className="empty-state">No subject attendance records are available.</p>;
              })()}
            </Panel>
          </div>
          <Panel title="Date-wise attendance history">
            <DataTable
              columns={["Date", "Subject", "Course code", "Status"]}
              rows={records.map((record) => ({
                key: record.id,
                cells: [dateLabel(record.class_date), record.course_name, record.course_code, <span className={`status-pill status-${record.status}`} key={record.status}>{record.status}</span>],
              }))}
              emptyMessage="No attendance history is available."
            />
          </Panel>
        </>
      )}

      {view === "results" && (
        <>
          <div className="detail-metrics">
            <MetricCard label="Overall score" value={`${overallResult.toFixed(2)}%`} detail={results.length ? `${resultScore} of ${resultTotal} marks` : "No marks recorded"} tone="purple" />
            <MetricCard label="Examinations" value={new Set(results.map((result) => result.exam_name)).size} detail="Recorded exam names" tone="blue" />
            <MetricCard label="Subjects assessed" value={new Set(results.map((result) => result.course_code)).size} tone="cyan" />
          </div>
          <Panel title="Subject performance">
            {results.length ? (
              <>
                <div className="overall-performance">
                  <div><span>Overall weighted score</span><strong>{overallResult.toFixed(2)}%</strong></div>
                  <div className="performance-bar"><span style={{ width: `${Math.min(Math.max(overallResult, 0), 100)}%` }} /></div>
                </div>
                <div className="performance-chart">
                  {results.map((result) => {
                    const percentage = Number(result.max_score) > 0 ? (Number(result.score) / Number(result.max_score)) * 100 : 0;
                    const safePercentage = Math.min(Math.max(percentage, 0), 100);
                    return <div className="performance-row" key={result.id}>
                      <div className="performance-label"><strong>{result.course_name}</strong><span>{result.exam_name} · {dateLabel(result.exam_date)}</span></div>
                      <div className="performance-bar"><span style={{ width: `${safePercentage}%` }} /></div>
                      <strong>{percentage.toFixed(2)}%</strong>
                    </div>;
                  })}
                </div>
              </>
            ) : <p className="empty-state">No examination results are available.</p>}
          </Panel>
          <Panel title="Examination result history">
            <DataTable
              columns={["Examination", "Date", "Subject", "Marks", "Grade", "Status"]}
              rows={results.map((result) => {
                const percentage = Number(result.max_score) > 0 ? (Number(result.score) / Number(result.max_score)) * 100 : 0;
                const grade = percentage >= 90 ? "A+" : percentage >= 80 ? "A" : percentage >= 70 ? "B+" : percentage >= 60 ? "B" : "C";
                return { key: result.id, cells: [result.exam_name, dateLabel(result.exam_date), result.course_name, `${result.score} / ${result.max_score}`, grade, <span className={`status-pill ${percentage >= 40 ? "status-present" : "status-absent"}`} key={result.id}>{percentage >= 40 ? "Pass" : "Fail"}</span>] };
              })}
              emptyMessage="No current or previous examination results are recorded."
            />
          </Panel>
          <p className="detail-note">Grades and pass status use the same score thresholds as the existing dashboard; no separate grade field is stored.</p>
        </>
      )}

      {view === "fees" && (
        <>
          <div className="detail-metrics">
            <MetricCard label="Total recorded fees" value={currency(totalFees)} tone="blue" />
            <MetricCard label="Paid" value={currency(paidFees)} tone="green" />
            <MetricCard label="Pending" value={currency(pendingFees)} detail="No payment processing is available" tone="purple" />
          </div>
          <Panel title="Fee items and status">
            <DataTable
              columns={["Fee item", "Amount", "Due date", "Status"]}
              rows={fees.map((fee) => ({ key: fee.id, cells: [fee.description, currency(fee.amount), dateLabel(fee.due_date), <span className={`status-pill ${fee.status === "paid" ? "status-present" : "status-absent"}`} key={fee.id}>{fee.status}</span>] }))}
              emptyMessage="No fee items are recorded."
            />
          </Panel>
          <Panel title="Recorded payment status">
            <p className="detail-note">The database records fee amount, due date, and paid/pending status only. It does not store transaction receipts, payment dates, or a separate fee-category field.</p>
            <div className="fee-category-list">
              {fees.map((fee) => <div key={fee.id}><span>{fee.description}</span><strong>{currency(fee.amount)}</strong><small>{fee.status}</small></div>)}
              {!fees.length && <p className="empty-state">No fee payment status records are available.</p>}
            </div>
          </Panel>
        </>
      )}

      {view === "timetable" && (
        <Panel title={`Weekly schedule · ${student.department || "Department"} · ${yearLabel}`}>
          <p className="detail-note">Teacher names are not stored in the timetable records.</p>
          {timetable.length ? (
            <div className="weekly-schedule">
              {timetable.map((item) => <article className={`schedule-card${item.day_of_week?.toLowerCase() === todayName.toLowerCase() ? " schedule-card-today" : ""}`} key={item.id}>
                <span className="schedule-day">{item.day_of_week}{item.day_of_week?.toLowerCase() === todayName.toLowerCase() && <b>Today</b>}</span>
                <div><strong>{item.course_name}</strong><span>{item.course_code}</span></div>
                <span>{item.start_time}–{item.end_time}</span>
                <span>{item.room || "Classroom not available"}</span>
                <span className="not-recorded">Teacher not recorded</span>
              </article>)}
            </div>
          ) : <p className="empty-state">No timetable entries are available for this department and year.</p>}
        </Panel>
      )}

      {view === "announcements" && (
        <Panel title="College notices">
          <div className="announcement-filters">
            <label>
              <span>Search announcements</span>
              <input value={announcementSearch} onChange={(event) => setAnnouncementSearch(event.target.value)} placeholder="Search title or message" />
            </label>
            <label>
              <span>Category</span>
              <select value={announcementCategory} onChange={(event) => setAnnouncementCategory(event.target.value)}>
                <option value="all">All categories</option>
                <option value="uncategorized">Category not provided</option>
              </select>
            </label>
          </div>
          <p className="detail-note">The announcement records do not include category, holiday, or event-type fields; category filtering is limited to uncategorized notices.</p>
          {announcementMatches.length ? (
            <div className="announcement-detail-list">
              {announcementMatches.map((item) => <article className="announcement-detail-card" key={item.id}>
                <div><span className="announcement-category">Category not provided</span><time>{dateLabel(item.published_at)}</time></div>
                <h3>{item.title}</h3>
                <p>{item.message}</p>
              </article>)}
            </div>
          ) : <p className="empty-state">No announcements match the current search.</p>}
        </Panel>
      )}

      {view === "assistant" && <ChatInterface student={student} messages={chatMessages} busy={chatBusy} onAsk={onAsk} Icon={Icon} fullPage />}

      {view === "settings" && (
        <div className="detail-grid settings-grid">
          <Panel title="Appearance and notifications">
            <div className="setting-item"><div><strong>Theme</strong><p>The current project uses its dark navy and purple theme.</p></div><span className="setting-state">Dark theme</span></div>
            <div className="setting-item"><div><strong>Profile preferences</strong><p>Editable profile preferences are not available in the current API.</p></div><span className="setting-state setting-unavailable">Not configured</span></div>
            <div className="setting-item"><div><strong>Notifications</strong><p>Notification preferences are not connected to a notification service.</p></div><span className="setting-state setting-unavailable">Not configured</span></div>
            <p className="detail-note">No preference changes are saved because this project has no settings API or preference storage.</p>
          </Panel>
          <Panel title="Account">
            <div className="detail-stat-list">
              <div><span>Signed-in account</span><strong>{authUser.username}</strong></div>
              <div><span>Role</span><strong className="capitalize">{authUser.role}</strong></div>
              {authUser.role === "student" && <div><span>Student number</span><strong>{student.student_number}</strong></div>}
            </div>
            <button type="button" className="logout-button settings-logout" onClick={onLogout}>Log out</button>
          </Panel>
          <ChangePasswordForm onChangePassword={onChangePassword} />
        </div>
      )}

      {view === "profile" && (
        <>
          <section className="panel profile-banner">
            <div className="student-avatar profile-banner-avatar">{student.full_name?.split(/\s+/).filter(Boolean).slice(0, 2).map((part) => part[0]).join("").toUpperCase()}</div>
            <div><p className="eyebrow">STUDENT PROFILE</p><h2>{student.full_name}</h2><p>{student.student_number} · {student.department} · {yearLabel}</p></div>
            <span className="profile-role">{authUser.role === "admin" ? "Administrator view" : "Student account"}</span>
          </section>
          <div className="detail-metrics">
            <MetricCard label="Attendance" value={formattedAttendancePercentage} detail={`${attendanceCounts.present ?? 0} present · ${attendanceCounts.absent ?? 0} absent · ${attendanceCounts.late ?? 0} late`} tone="green" />
            <MetricCard label="Recorded classes" value={totalAttendanceClasses} tone="blue" />
            <MetricCard label="Overall exam score" value={`${overallResult.toFixed(2)}%`} tone="purple" />
            <MetricCard label="Pending fees" value={currency(pendingFees)} tone="cyan" />
          </div>
          <div className="detail-grid">
            <Panel title="Student information"><StudentFields student={student} /><p className="detail-note">No profile photo is stored in the database; the avatar displays the student's initials.</p></Panel>
            <Panel title="Academic summary">
              <div className="detail-stat-list">
                <div><span>Department</span><strong>{student.department || "Not available"}</strong></div>
                <div><span>Year</span><strong>{yearLabel}</strong></div>
                <div><span>Semester</span><strong className="not-recorded">Not stored</strong></div>
                <div><span>Result records</span><strong>{results.length}</strong></div>
                <div><span>Attendance records</span><strong>{totalAttendanceClasses}</strong></div>
              </div>
            </Panel>
          </div>
          <Panel title="Account information">
            <div className="detail-stat-list">
              <div><span>Username</span><strong>{authUser.username}</strong></div>
              <div><span>Role</span><strong className="capitalize">{authUser.role}</strong></div>
              <div><span>Account password</span><strong>Stored securely by the authentication service</strong></div>
            </div>
          </Panel>
        </>
      )}

      {view === "analytics" && (
        <AdminAnalyticsView authUser={authUser} onNavigate={onNavigate} Icon={Icon} />
      )}
    </div>
  );
}

export { ChangePasswordForm, ChatInterface };
