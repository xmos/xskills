---
name: xmos-diagrams
description: Use when drawing, updating or reviewing diagrams for XMOS projects and documentation, including hardware block diagrams, tile and thread/task layouts, channel and data-flow diagrams, host-to-board connections, and app-note figures. Provides defaults for shape, colour and editable SVG when no customer or project style is specified.
---

# Drawing diagrams for XMOS projects

Use the customer's requested style first. For choices they leave open, follow
the project's existing diagram conventions, then use the defaults below.

## Decide what the diagram should explain

- For setup, show the host, board, connectors and required cables. Distinguish a data
  link from a DEBUG/XTAG connection when both are present.
- For task architecture, show placement and communication. Check the top-level
  `par`/`PAR_JOBS`, channel or interface declarations, and target `.xn` before
  labelling boundaries, ports or links. Label a task as software; label a logical
  core or hardware thread only when that mapping is known. See
  [the XS3 architecture reference](https://www.xmos.com/documentation/XM-014007-PS/html/doc/rst/xs3-arch-inst.html)
  and [multi-tile architecture](../xmos-multi-tile-architecture/SKILL.md) for placement.
- For protocol or packet diagrams, show the header, fields and units relevant to
  the text. Use a separate figure when adding wire detail would make a setup or
  task diagram hard to read.

## Use a consistent visual language

- **Default to rounded rectangles for threads and software tasks.** Give
  related tasks the same shape and corner radius. Put them inside a larger
  labelled outline for a tile, device or host; make containment visually
  distinct from a task.
- Use connectors for actual communication. Point an arrow in the direction of
  data flow; use two heads for a bidirectional exchange. Label it with the
  channel, interface, protocol or signal when that helps the reader follow the
  code. Explain any dashed lines, such as optional connections.
- For a new XMOS-styled figure, green `#00c850`, blue `#2b9cff` and charcoal
  `#222222` are practical approximations of colours in the
   [XMOS brand case study](https://commplicated.design/case/xmos). Use dark
   text on bright green task blocks. On a light canvas, use charcoal for
   connectors, labels and outlines around green blocks. On a charcoal canvas,
   use blue for connections and light text for labels. A thin blue-to-green
   accent rule can be decorative; use labels and line styles to carry meaning
   through grayscale and printing.
  For product and board spelling, see
  [XMOS branding](../xmos-branding/SKILL.md).
- Align related blocks to a grid, leave room for arrowheads, and keep labels
  horizontal. Use the caption for context so the diagram itself can stay brief.

## Deliver editable SVG

Prefer a self-contained `.svg` with a `viewBox`, live text, common font fallbacks,
and `<title>` and `<desc>` elements. Avoid external fonts, images, styles,
scripts and `foreignObject` in documentation SVGs; verify that the figure
survives the project's HTML and print renderers. Keep the SVG source even if a
published format needs a raster export. Use PNG for screenshots rather than
tracing the interface; label mock-ups and simulated results in the caption.

The [sample-processing pipeline](assets/sample-processing-pipeline.svg) shows
two rounded task boxes inside a labelled tile boundary, joined by a channel.
It uses the charcoal canvas and blue-to-green accent.

Use the project's figure convention, for example `doc/img/` with a reStructuredText
`figure` directive, descriptive alt text and a caption. Render the SVG, then open
it in the built documentation at its displayed size. Check for clipped text,
unintended arrow connections, poor contrast and unreadable labels.
