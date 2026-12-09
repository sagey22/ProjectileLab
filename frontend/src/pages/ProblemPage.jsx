import { useRef, useState } from 'react'
import { solveProblem } from '../api'
import Latex from '../components/Latex'
import Solution from '../components/Solution'
import TrajectoryPlot, { RUN_COLORS } from '../components/TrajectoryPlot'

const MAX_PINS = 3

function startingValues(problem) {
  const values = {}
  problem.fields.forEach((f) => {
    values[f.key] = Number(problem.defaults[f.key]).toFixed(f.decimals)
  })
  return values
}

function sameNumber(a, b) {
  return Number(a) === Number(b)
}

// A short name for a run, built from its inputs, e.g. "v₀ = 50, θ = 60, y₀ = 0".
function runLabel(problem, nums) {
  return problem.fields.map((f) => `${f.short} = ${nums[f.key]}`).join(', ')
}

export default function ProblemPage({ problem, onBack }) {
  const [values, setValues] = useState(() => startingValues(problem))
  const [fieldErrors, setFieldErrors] = useState({})
  const [message, setMessage] = useState('')
  const [loading, setLoading] = useState(false)
  const [run, setRun] = useState(null) // latest successful result: { data, inputs, label }
  const [pins, setPins] = useState([])
  const [status, setStatus] = useState({ completed: Boolean(problem.completed), attempts: problem.attempts || 0 })
  const [lastOriginal, setLastOriginal] = useState(null) // did the latest run use the original values?
  const requestId = useRef(0)
  const pinId = useRef(0)

  // The shown results are "outdated" when the fields differ from the inputs that were solved.
  const stale =
    run !== null && problem.fields.some((f) => !sameNumber(values[f.key], run.inputs[f.key]))

  function changeValue(key, text) {
    setValues((old) => ({ ...old, [key]: text }))
    setFieldErrors((old) => ({ ...old, [key]: undefined }))
  }

  function reset() {
    setValues(startingValues(problem))
    setFieldErrors({})
    setMessage('')
  }

  async function generate() {
    // The browser only checks for empty or non-numeric text. The C++ backend checks the ranges.
    const errors = {}
    const nums = {}
    problem.fields.forEach((f) => {
      const text = values[f.key].trim()
      const n = Number(text)
      if (text === '' || Number.isNaN(n)) errors[f.key] = 'Enter a number.'
      else nums[f.key] = n
    })
    if (Object.keys(errors).length > 0) {
      setFieldErrors(errors)
      return
    }

    // A later click always wins, even if an earlier request answers last.
    const id = ++requestId.current
    setLoading(true)
    setMessage('')
    setFieldErrors({})
    const result = await solveProblem(problem.type, problem.mode, nums, problem.find, problem.code)
    if (id !== requestId.current) return
    setLoading(false)

    if (result.ok) {
      setRun({ data: result.data, inputs: { ...values }, label: runLabel(problem, nums) })
      const saved = result.data.progress
      if (saved) {
        setStatus({ completed: saved.completed, attempts: saved.attempts })
        setLastOriginal(saved.original)
      }
    } else {
      setFieldErrors(result.errors || {})
      setMessage(result.message || '')
    }
  }

  function pinRun() {
    if (!run || stale || pins.length >= MAX_PINS) return
    setPins((old) => [...old, { id: ++pinId.current, label: run.label, data: run.data }])
  }

  function unpin(id) {
    setPins((old) => old.filter((p) => p.id !== id))
  }

  const plotRuns = run
    ? [{ label: `Current: ${run.label}`, plot: run.data.plot }, ...pins.map((p) => ({ label: p.label, plot: p.data.plot }))]
    : []

  const compareColumns = run ? [{ label: 'Current', data: run.data }, ...pins.map((p, i) => ({ label: `Pin ${i + 1}`, data: p.data, id: p.id }))] : []

  return (
    <div className="pp">
      <button className="pp-back" onClick={onBack}>← Back to dashboard</button>

      <section className="pp-card">
        <div className="pp-head">
          <span className="pp-code">{problem.code}</span>
          <h2>{problem.title}</h2>
          <span className={`level ${problem.level.toLowerCase()}`}>{problem.level}</span>
          {status.completed ? (
            <span className="status-tag status-done">✓ Completed</span>
          ) : (
            status.attempts > 0 && <span className="status-tag status-tried">In progress</span>
          )}
        </div>
        <p>{problem.summary}</p>
        {problem.bookText && <blockquote className="pp-book">{problem.bookText}</blockquote>}
        {problem.note && <p className="pp-muted pp-small">{problem.note}</p>}
        <div className="pp-find-row">
          <strong>Find:</strong>
          <ul className="pp-list">
            {problem.asks.map((a) => <li key={a}>{a}</li>)}
          </ul>
        </div>
      </section>

      <div className="pp-grid">
        <section className="pp-card">
          <h3>Inputs</h3>
          <p className="pp-muted pp-small">Change any value, then press Generate Answer.</p>
          {problem.fields.map((f) => (
            <div className="pp-field" key={f.key}>
              <label htmlFor={`in-${f.key}`}>
                <span>{f.label}</span>
                <Latex tex={f.symbol} />
              </label>
              <div className={`pp-input ${fieldErrors[f.key] ? 'has-error' : ''}`}>
                <input
                  id={`in-${f.key}`}
                  type="text"
                  inputMode="decimal"
                  value={values[f.key]}
                  onChange={(e) => changeValue(f.key, e.target.value)}
                  onKeyDown={(e) => e.key === 'Enter' && generate()}
                />
                {f.unit && <span className="pp-unit">{f.unit}</span>}
              </div>
              {fieldErrors[f.key] && <p className="pp-error">{fieldErrors[f.key]}</p>}
            </div>
          ))}
          {message && <p className="pp-error pp-banner">{message}</p>}
          {run && !stale && lastOriginal !== null && (
            <p className={`pp-hint ${lastOriginal ? 'pp-hint-ok' : ''}`}>
              {lastOriginal
                ? '✓ These are the problem’s original values, so this run counts toward completing it.'
                : 'These values differ from the problem, so this run does not count toward completion. Use “Reset to problem values” and generate again to complete it.'}
            </p>
          )}
          <div className="pp-buttons">
            <button className="primary-button" onClick={generate} disabled={loading}>
              {loading ? 'Calculating...' : 'Generate Answer'}
            </button>
            <button className="pp-secondary" onClick={reset}>Reset to problem values</button>
          </div>
        </section>

        <section className="pp-card">
          <div className="pp-plot-head">
            <h3>Trajectory</h3>
            {run && (
              <button
                className="pp-secondary"
                onClick={pinRun}
                disabled={stale || pins.length >= MAX_PINS}
                title={stale ? 'Generate an answer for the current values first' : ''}
              >
                {pins.length >= MAX_PINS ? 'Pin limit reached' : 'Pin this run to compare'}
              </button>
            )}
          </div>
          {run ? (
            <>
              {stale && (
                <p className="pp-stale">Outdated: the inputs changed. Press Generate Answer to update the graph and solution.</p>
              )}
              <TrajectoryPlot runs={plotRuns} stale={stale} />
              {pins.length > 0 && (
                <div className="pp-pins">
                  {pins.map((p, i) => (
                    <span className="pp-pin" key={p.id} style={{ borderColor: RUN_COLORS[i + 1] }}>
                      <span className="pp-dot" style={{ background: RUN_COLORS[i + 1] }} />
                      {p.label}
                      <button onClick={() => unpin(p.id)} aria-label="Remove pinned run">×</button>
                    </span>
                  ))}
                </div>
              )}
            </>
          ) : (
            <div className="pp-empty">Press Generate Answer to see the trajectory and the full solution.</div>
          )}
        </section>
      </div>

      {run && pins.length > 0 && (
        <section className="pp-card">
          <h3>Compare runs</h3>
          <div className="pp-table-wrap">
            <table className="pp-table">
              <thead>
                <tr>
                  <th></th>
                  {compareColumns.map((c, i) => (
                    <th key={c.label}>
                      <span className="pp-dot" style={{ background: RUN_COLORS[i] }} /> {c.label}
                    </th>
                  ))}
                </tr>
              </thead>
              <tbody>
                {run.data.given.map((g, row) => (
                  <tr key={g.key} className="pp-input-row">
                    <td><Latex tex={g.symbol} />{g.unit ? ` (${g.unit})` : ''}</td>
                    {compareColumns.map((c) => {
                      const mine = c.data.given[row]
                      const changed = !sameNumber(mine.value, g.value)
                      return <td key={c.label} className={changed ? 'pp-changed' : ''}>{mine.display}</td>
                    })}
                  </tr>
                ))}
                {run.data.find.map((f) => (
                  <tr key={f.key}>
                    <td>{f.label}{f.unit ? ` (${f.unit})` : ''}</td>
                    {compareColumns.map((c) => (
                      <td key={c.label}><strong>{c.data.results[f.key].display}</strong></td>
                    ))}
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
          <p className="pp-muted pp-small">Inputs that differ from the current run are highlighted.</p>
        </section>
      )}

      {run && (
        <section className="pp-card" style={{ opacity: stale ? 0.45 : 1 }}>
          <div className="pp-plot-head">
            <h3>Step-by-step solution</h3>
            {stale && <span className="pp-tag pp-tag-warn">Outdated</span>}
          </div>
          <Solution data={run.data} />
        </section>
      )}
    </div>
  )
}