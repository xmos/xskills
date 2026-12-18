---
name: xmos-diagrams
description: Use when drawing, updating or reviewing XMOS project diagrams, such as hardware block diagrams, tile and thread/task layouts, channel and data-flow diagrams, host-to-board connections, and figures for app notes or user guides. Prefer editable SVG, use rounded rectangles for threads and tasks, and apply the project's XMOS palette and figure conventions.
---

# Drawing diagrams for XMOS projects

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

- **Use rounded rectangles for threads and software tasks.** Give related tasks
  the same shape and corner radius. Put them inside a larger labelled outline
  for a tile, device or host; make containment visually distinct from a task.
- Use connectors for actual communication. Point an arrow in the direction of
  data flow; use two heads for a bidirectional exchange. Label it with the
  channel, interface, protocol or signal when that helps the reader follow the
  code. Explain any dashed lines, such as optional connections.
- Follow the existing project's style. When starting a new figure, AN02062's
  [task diagram](https://github.com/xmosnotes/an02062/blob/5a9ad6945a6305441a66159e5e9085ee52b559a2/doc/img/task_diagram.svg)
  is a useful reference: lime `#b8e720` for task blocks and blue `#1399db` for
  connections. Charcoal `#17181a` with light text is an option for a dark figure.
  Use dark text on lime. Use labels and line styles as well as colour so the
  meaning survives grayscale and printing. For product and board spelling,
  see [XMOS branding](../xmos-branding/SKILL.md).
- Align related blocks to a grid, leave room for arrowheads, and keep labels
  horizontal. Use the caption for context so the diagram itself can stay brief.

## Deliver editable SVG

Prefer a self-contained `.svg` with a `viewBox`, live text, common font fallbacks,
and `<title>` and `<desc>` elements. Avoid external fonts, images, styles,
scripts and `foreignObject` in documentation SVGs; verify that the figure
survives the project's HTML and print renderers. Keep the SVG source even if a
published format needs a raster export. Use PNG for screenshots rather than
tracing the interface; label mock-ups and simulated results in the caption.

This small SVG excerpt follows AN02062's
[USB task wiring](https://github.com/xmosnotes/an02062/blob/5a9ad6945a6305441a66159e5e9085ee52b559a2/app_an02062/src/main.xc):

```svg
<svg xmlns="http://www.w3.org/2000/svg" width="520" height="152" viewBox="0 0 520 152"
     font-family="Helvetica, Arial, sans-serif">
  <title>USB control tasks</title>
  <desc>XUD_Main and Endpoint0 exchange transfers over EP0 channels on the USB tile.</desc>
  <defs>
    <marker id="arrow" viewBox="0 0 10 10" refX="9" refY="5"
            markerWidth="5" markerHeight="5" orient="auto-start-reverse">
      <path d="M0 0 L10 5 L0 10 Z" fill="#1399db"/>
    </marker>
  </defs>
  <rect x="1" y="1" width="518" height="150" fill="#f3f5f6" stroke="#6c777e"/>
  <text x="22" y="30" font-size="17" fill="#17181a">USB tile</text>
  <g fill="#b8e720">
    <rect x="22" y="61" width="142" height="60" rx="10"/>
    <rect x="356" y="61" width="142" height="60" rx="10"/>
  </g>
  <g text-anchor="middle" font-size="16" fill="#17181a">
    <text x="93" y="97">XUD_Main</text>
    <text x="427" y="97">Endpoint0</text>
    <text x="260" y="79">EP0 IN / OUT</text>
  </g>
  <path d="M176 91 H344" stroke="#1399db" stroke-width="2.5"
        marker-start="url(#arrow)" marker-end="url(#arrow)"/>
</svg>
```

Use the project's figure convention, for example `doc/img/` with a reStructuredText
`figure` directive, descriptive alt text and a caption. Render the SVG, then open
it in the built documentation at its displayed size. Check for clipped text,
unintended arrow connections, poor contrast and unreadable labels.
