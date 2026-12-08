import { useState, useEffect } from 'react'
import './App.css'

const problems = Array.from({ length: 50 }, (_, index) => ({
  id: index + 1,
  title: `Problem ${String(index + 1).padStart(2, '0')}`,
  topic: 'Projectile Motion',
  level: ['Beginner', 'Intermediate', 'Advanced'][index % 3],
}))

function App() {
  const [search, setSearch] = useState('')
  const [filter, setFilter] = useState('All')
  const [selectedProblem, setSelectedProblem] = useState(null)
  const [backendOk, setBackendOk] = useState(null)

  useEffect(() => {
    fetch('/api/health')
      .then((res) => res.json())
      .then((data) => setBackendOk(data.status === 'ok'))
      .catch(() => setBackendOk(false))
  }, [])

  const filteredProblems = problems.filter((problem) => {
    const matchesSearch = problem.title.toLowerCase().includes(search.toLowerCase())
    const matchesFilter = filter === 'All' || problem.level === filter

    return matchesSearch && matchesFilter
  })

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
          <button className="nav-item active">▦ Dashboard</button>
          <button className="nav-item">◎ Problems</button>
          <button className="nav-item">⌁ Simulation</button>
          <button className="nav-item">◷ Progress</button>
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
            <span className="breadcrumb">Workspace / Dashboard</span>
            <h1>Dashboard</h1>
          </div>
          <div style={{ display: 'flex', alignItems: 'center', gap: '12px' }}>
            <span style={{ display: 'flex', alignItems: 'center', gap: '6px', fontSize: '14px' }}>
              <span
                style={{
                  width: 10,
                  height: 10,
                  borderRadius: '50%',
                  background:
                    backendOk === null ? '#94a3b8' : backendOk ? '#22c55e' : '#ef4444',
                }}
              />
              {backendOk === null
                ? 'Checking...'
                : backendOk
                  ? 'Backend connected'
                  : 'Backend offline'}
            </span>
            <div className="user-avatar">S</div>
          </div>
        </header>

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
              <h3>50</h3>
            </div>
          </div>
          <div className="stat-card">
            <span className="stat-icon">✓</span>
            <div>
              <p>Completed</p>
              <h3>0</h3>
            </div>
          </div>
          <div className="stat-card">
            <span className="stat-icon">◷</span>
            <div>
              <p>Remaining</p>
              <h3>50</h3>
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

          <div className="problem-grid">
            {filteredProblems.map((problem) => (
              <button
                className="problem-card"
                key={problem.id}
                onClick={() => setSelectedProblem(problem)}
              >
                <div className="card-top">
                  <span className="problem-number">
                    {String(problem.id).padStart(2, '0')}
                  </span>
                  <span className={`level ${problem.level.toLowerCase()}`}>
                    {problem.level}
                  </span>
                </div>
                <h3>{problem.title}</h3>
                <p>{problem.topic}</p>
                <div className="card-footer">
                  <span>View problem</span>
                  <span>→</span>
                </div>
              </button>
            ))}
          </div>

          {filteredProblems.length === 0 && (
            <div className="empty-state">
              No problems found. Try another search.
            </div>
          )}
        </section>

        {selectedProblem && (
          <div className="modal-backdrop" onClick={() => setSelectedProblem(null)}>
            <div className="problem-modal" onClick={(event) => event.stopPropagation()}>
              <button
                className="close-button"
                onClick={() => setSelectedProblem(null)}
              >
                ×
              </button>
              <span className="eyebrow">PROJECTILE MOTION</span>
              <h2>{selectedProblem.title}</h2>
              <p>
                Problem details and given values will be added here.
                You will be able to solve the problem and view its
                step-by-step solution.
              </p>
              <button
                className="primary-button"
                onClick={() => setSelectedProblem(null)}
              >
                Back to dashboard
              </button>
            </div>
          </div>
        )}
      </main>
    </div>
  )
}

export default App