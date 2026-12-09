// All requests to the C++ backend. No physics is calculated in the browser.

const OFFLINE_MESSAGE = 'Cannot reach the backend. Make sure the C++ server is running.'
const OLD_BACKEND_MESSAGE =
  'The backend is running but does not recognize this request. It is probably an older build: stop it, rebuild it, and start it again.'

// Sends a request and reports what happened without throwing.
async function request(url, options) {
  let res
  try {
    res = await fetch(url, options)
  } catch {
    return { ok: false, status: 0, body: null }
  }
  let body = null
  try {
    body = await res.json()
  } catch {
    body = null // not JSON (for example an empty 404, or the dev proxy's error page)
  }
  if (res.ok && body !== null) return { ok: true, data: body }
  return { ok: false, status: res.status, body }
}

// Picks a helpful message for a failed request.
function failureMessage(r, fallback) {
  if (r.status === 0 || (r.body === null && r.status >= 500)) return OFFLINE_MESSAGE
  if (r.body === null && r.status === 404) return OLD_BACKEND_MESSAGE
  return (r.body && r.body.error) || fallback
}

// ---- Problem library and progress (stored in SQLite by the backend)

export async function loadProblems() {
  const r = await request('/api/problems')
  if (r.ok) return { ok: true, data: r.data.problems }
  return { ok: false, message: failureMessage(r, 'The problem list could not be loaded.') }
}

export async function loadProblem(code) {
  const r = await request(`/api/problems/${encodeURIComponent(code)}`)
  if (r.ok) return { ok: true, data: r.data }
  return { ok: false, message: failureMessage(r, 'This problem could not be loaded.') }
}

export async function loadProgress() {
  const r = await request('/api/progress')
  if (r.ok) return { ok: true, data: r.data }
  return { ok: false, message: failureMessage(r, 'Progress could not be loaded.') }
}

export async function resetAllProgress() {
  const r = await request('/api/progress', { method: 'DELETE' })
  if (r.ok) return { ok: true, data: r.data }
  return { ok: false, message: failureMessage(r, 'Progress could not be reset.') }
}

// ---- Solving

// Sends the problem inputs to the backend. When `problemCode` is given, the backend also
// saves the attempt. Returns { ok: true, data } or { ok: false, errors, message }.
export async function solveProblem(type, mode, inputs, find, problemCode) {
  const r = await request('/api/solve', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ type, mode, inputs, find, problem: problemCode }),
  })
  if (r.ok) return { ok: true, data: r.data }
  if (r.body && r.body.errors) return { ok: false, errors: r.body.errors }
  return { ok: false, errors: {}, message: failureMessage(r, 'The backend could not solve this problem.') }
}