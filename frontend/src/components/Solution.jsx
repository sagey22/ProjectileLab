import Latex from './Latex'

const LABELS = {
  formula: 'Formula',
  substitution: 'Substitute the values',
  calculation: 'Calculate',
}

// Displays the step-by-step solution that the C++ backend generated.
export default function Solution({ data }) {
  return (
    <div className="pp-solution">
      <h3>1. Given values</h3>
      <ul className="pp-list">
        {data.given.map((g) => (
          <li key={g.key}>
            <Latex tex={g.symbol} /> = {g.display} {g.unit}
            <span className="pp-muted"> ({g.label})</span>
          </li>
        ))}
      </ul>

      <h3>2. Required unknowns</h3>
      <ul className="pp-list">
        {data.find.map((f) => (
          <li key={f.key}>
            <Latex tex={f.symbol} />
            <span className="pp-muted"> {f.label}{f.unit ? ` (${f.unit})` : ''}</span>
          </li>
        ))}
      </ul>
      <p className="pp-muted pp-small">{data.assumptions.join(' ')}</p>

      <h3>3. Solution</h3>
      {data.blocks.map((block, i) => (
        <div className="pp-block" key={block.key}>
          <div className="pp-block-title">
            <span>{String.fromCharCode(97 + i)}) {block.title}</span>
            {!block.requested && <span className="pp-tag">Needed for a later step</span>}
          </div>
          {block.lines.map((line, j) => {
            if (line.kind === 'explain') {
              return <p className="pp-explain" key={j}>{line.text}</p>
            }
            if (line.kind === 'answer') {
              return (
                <div className="pp-answer" key={j}>
                  <Latex tex={line.latex} display />
                </div>
              )
            }
            return (
              <div className="pp-step" key={j}>
                {LABELS[line.kind] && <span className="pp-step-label">{LABELS[line.kind]}</span>}
                <Latex tex={line.latex} display />
              </div>
            )
          })}
        </div>
      ))}

      <h3>4. Final answers</h3>
      <div className="pp-final">
        {data.find.map((f) => (
          <div className="pp-final-row" key={f.key}>
            <span>{f.label}</span>
            <strong>
              <Latex tex={f.symbol} /> = {f.display} {f.unit}
            </strong>
          </div>
        ))}
      </div>
    </div>
  )
}