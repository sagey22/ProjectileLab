import Plotly from 'plotly.js/dist/plotly-cartesian.min'
import createPlotlyComponent from 'react-plotly.js/factory'

const Plot = createPlotlyComponent(Plotly)

export const RUN_COLORS = ['#2f7d5b', '#e07a1f', '#3b6fd1', '#b0457a']

// Shows the current run (solid) and any pinned runs (dashed) on one graph.
// `runs` is a list of { label, plot } where plot is the backend's plot data.
export default function TrajectoryPlot({ runs, stale }) {
  if (runs.length === 0) return null

  const current = runs[0].plot
  const data = []

  // Pinned runs first so the current run is drawn on top.
  runs.slice(1).forEach((run, i) => {
    data.push({
      x: run.plot.x,
      y: run.plot.y,
      mode: 'lines',
      name: run.label,
      line: { color: RUN_COLORS[i + 1], width: 2, dash: 'dash' },
      hovertemplate: 'x = %{x:.2f} m<br>y = %{y:.2f} m<extra>' + run.label + '</extra>',
    })
  })

  data.push({
    x: current.x,
    y: current.y,
    mode: 'lines',
    name: runs[0].label,
    line: { color: RUN_COLORS[0], width: 3 },
    hovertemplate: 'x = %{x:.2f} m<br>y = %{y:.2f} m<extra></extra>',
  })

  data.push({
    x: [current.launch.x, current.peak.x, current.landing.x],
    y: [current.launch.y, current.peak.y, current.landing.y],
    mode: 'markers+text',
    name: 'Key points',
    text: ['Launch', 'Highest point', 'Landing'],
    textposition: ['top right', 'top center', 'top left'],
    marker: { color: '#173b35', size: 9 },
    hovertemplate: '%{text}<br>x = %{x:.2f} m<br>y = %{y:.2f} m<extra></extra>',
  })

  // Arrows for the launch velocity components. Their length is only for display.
  const span = Math.max(current.landing.x, current.peak.y, 1)
  const big = Math.max(Math.abs(current.components.vx), Math.abs(current.components.vy0), 1e-9)
  const k = (0.18 * span) / big
  // An arrow annotation draws its text at the tail, so the label is a separate annotation at the tip.
  const arrow = (dx, dy, color) => ({
    x: current.launch.x + dx,
    y: current.launch.y + dy,
    ax: current.launch.x,
    ay: current.launch.y,
    xref: 'x',
    yref: 'y',
    axref: 'x',
    ayref: 'y',
    showarrow: true,
    arrowhead: 2,
    arrowwidth: 2,
    arrowcolor: color,
    text: '',
  })
  const label = (dx, dy, text, color, xanchor, yanchor) => ({
    x: current.launch.x + dx,
    y: current.launch.y + dy,
    xref: 'x',
    yref: 'y',
    showarrow: false,
    text,
    xanchor,
    yanchor,
    font: { color, size: 13 },
  })
  const annotations = []
  if (Math.abs(current.components.vx) > 1e-9) {
    annotations.push(arrow(k * current.components.vx, 0, '#8a5a00'))
    annotations.push(label(k * current.components.vx, 0, ' vₓ', '#8a5a00', 'left', 'middle'))
  }
  if (Math.abs(current.components.vy0) > 1e-9) {
    annotations.push(arrow(0, k * current.components.vy0, '#7a2e8a'))
    annotations.push(label(0, k * current.components.vy0, 'v₀ᵧ', '#7a2e8a', 'center', 'bottom'))
  }

  const layout = {
    autosize: true,
    height: 400,
    margin: { l: 60, r: 20, t: 20, b: 55 },
    paper_bgcolor: 'rgba(0,0,0,0)',
    plot_bgcolor: '#fbfcfb',
    xaxis: { title: { text: 'Horizontal distance (m)' }, zeroline: false, gridcolor: '#e6ece8' },
    yaxis: { title: { text: 'Height (m)' }, zeroline: false, gridcolor: '#e6ece8', rangemode: 'tozero' },
    legend: { orientation: 'h', y: -0.22 },
    annotations,
    shapes: [
      {
        type: 'line', xref: 'paper', x0: 0, x1: 1, y0: 0, y1: 0,
        line: { color: '#6b7f75', width: 2 },
      },
    ],
    font: { family: 'DM Sans, sans-serif', color: '#1e293b' },
  }

  return (
    <div style={{ opacity: stale ? 0.45 : 1, transition: 'opacity 0.2s' }}>
      <Plot
        data={data}
        layout={layout}
        config={{ responsive: true, displaylogo: false }}
        useResizeHandler
        style={{ width: '100%' }}
      />
    </div>
  )
}