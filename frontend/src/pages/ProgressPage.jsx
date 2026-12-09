import { useState } from 'react'
import { resetAllProgress } from '../api'

// Shows how much the student has completed. All numbers come from the backend.
export default function ProgressPage({ progress, problems, onReset, onOpen }) {
  const [confirming, setConfirming] = useState(false)
  const [working, setWorking] = useState(false)
  const [message, setMessage] = useState('')

  const ready = problems.filter((p) => p.ready)
  const started = ready.filter((p) => p.attempts > 0 && !p.completed)
  const completed = ready.filter((p) => p.completed)
  const untouched = ready.filter((p) => p.attempts === 0)
  const comingSoon = problems.length - ready.length

  async function reset() {
    setWorking(true)
    const result = await resetAllProgress()
    setWorking(false)
    setConfirming(false)
    setMessage(result.ok ? 'Progress has been reset.' : result.message)
    onReset()
  }

  return (
    <div className="pp">
      <section className="stats">
        <div className="stat-card">
          <span className="stat-icon">✓</span>
          <div>
            <p>Completed</p>
            <h3>{progress.completed} / {progress.total}</h3>
          </div>
        </div>
        <div className="stat-card">
          <span className="stat-icon">◷</span>
          <div>
            <p>Completion</p>
            <h3>{progress.percent.toFixed(0)}%</h3>
          </div>
        </div>
        <div className="stat-card">
          <span className="stat-icon">⌁</span>
          <div>
            <p>Answers generated</p>
            <h3>{progress.attempts}</h3>
          </div>
        </div>
      </section>

      <section className="pp-card">
        <h3>Overall progress</h3>
        <div className="progress-bar" role="progressbar" aria-valuenow={Math.round(progress.percent)} aria-valuemin="0" aria-valuemax="100">
          <div className="progress-fill" style={{ width: `${progress.percent}%` }} />
        </div>
        <p className="pp-muted pp-small">
          A problem is completed when you generate its answer using the problem’s original values.
          {comingSoon > 0 && ` ${comingSoon} problems are not available yet.`}
        </p>
      </section>

      <section className="pp-card">
        <h3>Completed ({completed.length})</h3>
        {completed.length === 0 && <p className="pp-muted">No problems completed yet.</p>}
        <div className="progress-chips">
          {completed.map((p) => (
            <button key={p.code} className="progress-chip done" onClick={() => onOpen(p.code)}>
              ✓ {p.code} <span>{p.title}</span>
            </button>
          ))}
        </div>

        <h3 style={{ marginTop: 22 }}>In progress ({started.length})</h3>
        {started.length === 0 && <p className="pp-muted">Nothing in progress.</p>}
        <div className="progress-chips">
          {started.map((p) => (
            <button key={p.code} className="progress-chip" onClick={() => onOpen(p.code)}>
              {p.code} <span>{p.title} · {p.attempts} {p.attempts === 1 ? 'attempt' : 'attempts'}</span>
            </button>
          ))}
        </div>

        <h3 style={{ marginTop: 22 }}>Not started ({untouched.length})</h3>
        <div className="progress-chips">
          {untouched.map((p) => (
            <button key={p.code} className="progress-chip" onClick={() => onOpen(p.code)}>
              {p.code} <span>{p.title}</span>
            </button>
          ))}
        </div>
      </section>

      <section className="pp-card">
        <h3>Reset progress</h3>
        <p className="pp-muted pp-small">Clears every attempt and completed problem. The problems themselves are kept.</p>
        {message && <p className="pp-hint pp-hint-ok">{message}</p>}
        {confirming ? (
          <div className="pp-buttons" style={{ flexDirection: 'row' }}>
            <button className="pp-danger" onClick={reset} disabled={working}>
              {working ? 'Resetting...' : 'Yes, reset everything'}
            </button>
            <button className="pp-secondary" onClick={() => setConfirming(false)}>Cancel</button>
          </div>
        ) : (
          <button className="pp-secondary" onClick={() => { setConfirming(true); setMessage('') }} disabled={progress.attempts === 0}>
            Reset progress
          </button>
        )}
      </section>
    </div>
  )
}