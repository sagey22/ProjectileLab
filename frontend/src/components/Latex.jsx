import katex from 'katex'
import 'katex/dist/katex.min.css'

// Draws a LaTeX string with KaTeX (works offline; fonts are bundled by Vite).
export default function Latex({ tex, display = false }) {
  const html = katex.renderToString(tex || '', {
    throwOnError: false,
    displayMode: display,
  })
  return <span dangerouslySetInnerHTML={{ __html: html }} />
}