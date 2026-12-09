import { useCallback, useEffect, useState } from 'react'
import './App.css'
import ProblemPage from './pages/ProblemPage'
import ProgressPage from './pages/ProgressPage'
import { loadProblem, loadProblems, loadProgress } from './api'

function App() {
  const [view, setView] = useState('dashboard') // 'dashboard' | 'progress' | 'problem'
  const [problems, setProblems] = useState([])
  const [progress, setProgress] = useState({ total: 50, completed: 0, remaining: 50, attempts: 0, percent: 0 })
  const [loadError, setLoadError] = useState('')
  const [loading, setLoading] = useState(true)
  const [selectedProblem, setSelectedProblem] = useState(null)
  const [opening, setOpening] = useState('')
  const [search, setSearch] = useState('')
  const [filter, setFilter] = useState('All')

  // Loads the problem list and progress from the C++ backend (which reads SQLite).
  const refresh = useCallback(async () => {
    const [list, prog] = await Promise.all([loadProblems(), loadProgress()])
    if (list.ok && prog.ok) {
      setProblems(list.data)
      setProgress(prog.data)
      setLoadError('')
    } else {
      setLoadError((list.ok ? prog.message : list.message) || 'The backend could not be reached.')
    }
    setLoading(false)
  }, [])

  useEffect(() => {
    refresh()
  }, [refresh])

  async function openProblem(code) {
    setOpening(code)
    const result = await loadProblem(code)
    setOpening('')
    if (result.ok) {
      setSelectedProblem(result.data)
      setView('problem')
    } else {
      setLoadError(result.message)
    }
  }

  function goTo(nextView) {
    setSelectedProblem(null)
    setView(nextView)
    refresh() // progress may have changed
  }

  const backendOk = loadError ? false : loading ? null : true

  const filteredProblems = problems.filter((problem) => {
    const matchesSearch = `${problem.code} ${problem.title}`.toLowerCase().includes(search.toLowerCase())
    const matchesFilter = filter === 'All' || problem.level === filter
    return matchesSearch && matchesFilter
  })

  const titles = {
    dashboard: ['Workspace / Dashboard', 'Dashboard'],
    progress: ['Workspace / Progress', 'Progress'],
    problem: [`Workspace / Problems / ${selectedProblem?.code}`, `Problem ${selectedProblem?.code}`],
  }

  return (
    <div className="app">
      <aside className="sidebar">
        <div className="brand">
          <div className="brand-icon">P</div>
          <div>
            <h2>ProjectileLab</h2>
            <span>Physics Learning Lab</span>
          </div>
        </div>

        <p className="nav-label">MENU</p>

        <nav>
          <button className={`nav-item ${view === 'dashboard' || view === 'problem' ? 'active' : ''}`} onClick={() => goTo('dashboard')}>▦ Dashboard</button>
          <button className="nav-item" onClick={() => goTo('dashboard')}>◎ Problems</button>
          <button className="nav-item" disabled title="Coming soon">⌁ Simulation</button>
          <button className={`nav-item ${view === 'progress' ? 'active' : ''}`} onClick={() => goTo('progress')}>◷ Progress</button>
        </nav>

        <div className="sidebar-bottom">
          <div className="help-card">
            <span>Need help?</span>
            <p>Review projectile motion concepts and formulas.</p>
          </div>
          <span className="version">ProjectileLab v1.0</span>
        </div>
      </aside>

      <main className="main-content">
        <header className="topbar">
          <div>
            <span className="breadcrumb">{titles[view][0]}</span>
            <h1>{titles[view][1]}</h1>
          </div>
          <div style={{ display: 'flex', alignItems: 'center', gap: '12px' }}>
            <span style={{ display: 'flex', alignItems: 'center', gap: '6px', fontSize: '14px' }}>
              <span
                style={{
                  width: 10,
                  height: 10,
                  borderRadius: '50%',
                  background: backendOk === null ? '#94a3b8' : backendOk ? '#22c55e' : '#ef4444',
                }}
              />
              {backendOk === null ? 'Checking...' : backendOk ? 'Backend connected' : 'Backend offline'}
            </span>
            <div className="user-avatar">S</div>
          </div>
        </header>

        {loadError && (
          <div className="banner-error">
            <span>{loadError}</span>
            <button onClick={refresh}>Try again</button>
          </div>
        )}

        {view === 'problem' && selectedProblem && (
          <ProblemPage key={selectedProblem.code} problem={selectedProblem} onBack={() => goTo('dashboard')} />
        )}

        {view === 'progress' && (
          <ProgressPage progress={progress} problems={problems} onReset={refresh} onOpen={openProblem} />
        )}

        {view === 'dashboard' && (
          <>
            <section className="welcome">
              <div>
                <span className="eyebrow">WELCOME TO PROJECTILELAB</span>
                <h2>Understand the motion.<br />Master the physics.</h2>
                <p>
                  Practice projectile motion problems and explore how objects
                  move through the air.
                </p>
              </div>
              <div className="welcome-illustration">
                <div className="orbit orbit-one"></div>
                <div className="orbit orbit-two"></div>
                <div className="projectile-ball"></div>
                <span>↗</span>
              </div>
            </section>

            <section className="stats">
              <div className="stat-card">
                <span className="stat-icon">▦</span>
                <div>
                  <p>Total Problems</p>
                  <h3>{progress.total}</h3>
                </div>
              </div>
              <div className="stat-card">
                <span className="stat-icon">✓</span>
                <div>
                  <p>Completed</p>
                  <h3>{progress.completed}</h3>
                </div>
              </div>
              <div className="stat-card">
                <span className="stat-icon">◷</span>
                <div>
                  <p>Remaining</p>
                  <h3>{progress.remaining}</h3>
                </div>
              </div>
            </section>

            <section className="problems-section">
              <div className="section-heading">
                <div>
                  <span className="eyebrow">PRACTICE AND LEARN</span>
                  <h2>Physics Problems</h2>
                  <p>Choose a problem to begin practicing.</p>
                </div>
                <span className="problem-count">{filteredProblems.length} problems</span>
              </div>

              <div className="problem-controls">
                <input
                  type="text"
                  placeholder="Search problems..."
                  value={search}
                  onChange={(event) => setSearch(event.target.value)}
                />

                <select value={filter} onChange={(event) => setFilter(event.target.value)}>
                  <option value="All">All Levels</option>
                  <option value="Beginner">Beginner</option>
                  <option value="Intermediate">Intermediate</option>
                  <option value="Advanced">Advanced</option>
                </select>
              </div>

              {loading && <div className="empty-state">Loading problems...</div>}

              <div className="problem-grid">
                {filteredProblems.map((problem) => (
                  <button
                    className={`problem-card ${problem.ready ? '' : 'pp-soon'} ${problem.completed ? 'is-completed' : ''}`}
                    key={problem.code}
                    disabled={!problem.ready || opening === problem.code}
                    onClick={() => openProblem(problem.code)}
                  >
                    <div className="card-top">
                      <span className="problem-number">{problem.code}</span>
                      {problem.ready ? (
                        <span className={`level ${problem.level.toLowerCase()}`}>{problem.level}</span>
                      ) : (
                        <span className="pp-soon-tag">Coming soon</span>
                      )}
                    </div>
                    <h3>{problem.title}</h3>
                    <p>{problem.category}</p>
                    <div className="card-footer">
                      <span>
                        {!problem.ready
                          ? 'Not available yet'
                          : problem.completed
                            ? '✓ Completed'
                            : problem.attempts > 0
                              ? 'In progress'
                              : 'Open problem'}
                      </span>
                      <span>{problem.ready ? '→' : ''}</span>
                    </div>
                  </button>
                ))}
              </div>

              {!loading && filteredProblems.length === 0 && !loadError && (
                <div className="empty-state">
                  No problems found. Try another search.
                </div>
              )}
            </section>
          </>
        )}
      </main>
    </div>
  )
}

export default App