// Sends the problem inputs to the C++ backend. No physics is calculated here.
// Returns { ok: true, data } or { ok: false, errors } (errors is { field: message }).
export async function solveProblem(type, inputs, find) {
  try {
    const res = await fetch('/api/solve', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ type, inputs, find }),
    })
    const body = await res.json()
    if (res.ok) return { ok: true, data: body }
    if (body.errors) return { ok: false, errors: body.errors }
    return { ok: false, errors: {}, message: body.error || 'The backend could not solve this problem.' }
  } catch {
    return {
      ok: false,
      errors: {},
      message: 'Cannot reach the backend. Make sure the C++ server is running.',
    }
  }
}