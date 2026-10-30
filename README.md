# DMFX

DMFX is an application suite for exploring, validating, and automating
build analysis. It combines an interactive desktop UI,
command-line tools, an ELD linker plugin and data APIs.

## What DMFX Provides

- **Interactive map exploration** — Inspect output sections, input sections,
  symbols, segments, linker-script rules, linker-script files, padding, and
  memory layout in views.
- **Input analysis** — Browse archive/object/member relationships and trace
  how input files, sections, and symbols contribute to the final image.
- **Offline HTML dashboards** — Export the built-in views with `--dashboard`
  for browser-based inspection and sharing, without starting the GUI.
- **ELF inspection and comparison** — Read ELF sections, symbols, and program headers, and
  combine ELF metadata with binary-map information.
- **Build comparison** — Compare two map files or ELF inputs to identify size
  and layout changes between builds.
- **ELD Linker integration** — Generate DMFX binary maps from ELD through the
  `DMFXPlugin` linker plugin.
- **Automation-friendly tools** — Convert ELD and GNU ld.bfd text maps,
  query maps deterministically, and consume map data from C++ or Python.
- **Actionable diagnostics** — Emit structured diagnostics with severity,
  category, source context, stable error codes, and key/value fields.

## Documentation

Detailed guides are available under `dmfx_app/docs/`:

Start with [Getting Started](dmfx_app/docs/getting-started.md) for prerequisites,
build and test instructions, Windows runtime deployment, documentation builds,
and your first DMFX run.

## Supported Inputs

The `dmfx` UI and `dmfx-query` command support these input workflows:

| Input | Purpose |
| --- | --- |
| `--map-file <path>` | Read a DMFX Bitsery binary map; archive payloads are also supported. |
| `--text-map <path>` | Convert and inspect an ELD text map. |
| `--gnu-map <path>` | Convert and inspect a GNU ld.bfd map. |
| `--archive <path>` | Inspect ELF members, sections, and symbols in a static archive. |
| `--elf <path>` | Inspect ELF metadata directly. |


In `Release` builds, debug, info, and warning log messages are suppressed.
Other build configurations emit these messages while critical and fatal diagnostics
remain enabled in every build configuration.

## Tools

### `dmfx`

Launches the GUI application. Use it to navigate summaries, section and symbol
tables, linker-script data, input-analysis trees, search, and build diffs.

```console
dmfx --map-file build/app.map.bin
dmfx --map-file build/app.map.bin --elf build/app.elf
dmfx --gnu-map build/app.map --input-analysis
```

Export an offline dashboard instead of launching the GUI:

```console
dmfx --dashboard --map-file build/app.map.bin
```

Open `dmfx_app.map.bin_dashboard/index.html` in the current working directory.
The left navigation includes Summary, Output Sections, Rules, Input Sections,
Symbols, Segments, Input Analysis, Search, and Linker Scripts. Dashboard export
also supports text maps, GNU maps, ELF files, and archives. See
[Offline HTML Dashboard](dmfx_app/docs/dashboard.md) for naming, interactions,
and supported options.

### `dmfx-query`

Produces deterministic text reports for CI, scripts, and validation tools.

```console
dmfx-query --map-file build/app.map.bin --summary-only
dmfx-query --elf build/app.elf
dmfx-query --archive build/libapp.a
```

### `text2binarymap`

Converts ELD text maps and GNU ld.bfd maps to the shared DMFX binary format.

```console
text2binarymap --text-map build/app.map
text2binarymap --gnu-map build/app.gnu.map -o build/app.map.bin
```

### `DMFXPlugin`

The ELD plugin records linker output into a DMFX binary map during the link.
It captures map records including output sections, inputs, symbols, rules,
segments, trampolines, common symbols, map-header data, and linker-script
files where the linker provides them.

### APIs

- **C++:** `MapData` provides typed access to map records, derived views, ELF
  metadata, input analysis, and diff helpers.
- **Python:** `DMFXPy` and `dmfx.py` support scripting and integration with
  analysis pipelines.

## License

Licensed under [BSD 3-Clause-Clear License](LICENSE)
