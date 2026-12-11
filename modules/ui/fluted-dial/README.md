# fluted-dial

The suite's rotary dial for Ouaricon WebView UIs, as one stylesheet. It draws a **fluted rim** and a **smooth cap** that never turn, an **ink index line** that does, and a **printed dot scale** over 270 degrees with larger dots at minimum, centre and maximum. The look is O-AnalogSaturation 2.0.1's (commit 2cd66e16). Version 1.1.0 adds a ring marker for concentric dual dials and moves the three hand ports onto the module: O-AnalogSaturation 2.0.4, O-AnalogEQ 1.5.9 and O-Marimba 1.16.7.

- **Licence:** AGPL-3.0-or-later (stylesheet, snippets, generator).
- **First consumers:** O-Tapestop 1.7.4 (seed knob family) and O-Comp 1.11.5 (vine-arc family), quick 261210-h2m. **1.1.0:** the three hand ports, O-AnalogSaturation 2.0.4, O-AnalogEQ 1.5.9 (concentric dual dial) and O-Marimba 1.16.7, quick 261210-lcj, each pixel-identical to its hand-ported render.
- **What it is not:** no JS, no drag, no value entry, no ARIA. Each plugin keeps its own interaction code; only the rotation write moves to `--fd-rot`.

```
fluted-dial/
├── module.yaml
├── css/fluted-dial.css        6 rules (1.1.0: + .fluted-dial-marker), --fd-* tokens read through var() fallbacks
├── snippets/dial.html         markup for both placements (copy-paste, not served)
├── snippets/getResource.cpp   1 provider branch (copy-paste, not compiled)
└── tools/dial-scale.js        dot-scale SVG generator (dev time, node built-ins), --selftest
```

## Integration (direct embed)

There is no CMake helper; the stylesheet is embedded like eb-garamond's.

1. **Append to the plugin's EXISTING single UI binary-data target.** Never add a second `juce_add_binary_data` target: one that defaults to `NAMESPACE BinaryData` duplicate-symbols at link time.
   ```cmake
       # Shared fluted dial stylesheet, from the fluted-dial module
       ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
   ```
2. **Paste the branch** from `snippets/getResource.cpp` into `getResource()`, before its final `return std::nullopt;`, in the file's own shape (helper or brace form; `UIBinaryData` or default `BinaryData`). URL `/css/fluted-dial.css`, MIME `text/css; charset=utf-8`.
3. **Link the stylesheet BEFORE the plugin's own stylesheet or inline `<style>`**, so the plugin's rules win every tie:
   ```html
   <link rel="stylesheet" href="css/fluted-dial.css" />
   <link rel="stylesheet" href="css/styles.css" />
   ```
4. **Add the class and the children** (`snippets/dial.html`): the dial element gains `fluted-dial`; its children are the generated scale SVG, `.fluted-dial-cap`, and `.fluted-dial-pointer > .fluted-dial-index`. If the knob lifts on hover or press, use placement A-lift instead (below).
5. **Re-point the rotation write.** Wherever the plugin turned a stem, a body or a vine, it now writes
   ```js
   el.style.setProperty('--fd-rot', (-135 + 270 * normalised) + 'deg');
   ```
   on the dial or any ancestor. The pointer inherits it; nothing else turns.
6. **Palette:** map the plugin's own tokens onto `--fd-*` in its `:root`. Unmapped tokens fall back to O-AnalogSaturation's wheat.

## Tokens

The stylesheet declares no custom properties. Every value below is a `var()` fallback, so a plugin token always wins.

| Token | Fallback | Drives |
|---|---|---|
| `--fd-flute-a` | `#E8D5B7` | light flute |
| `--fd-flute-b` | `#B79D78` | dark flute |
| `--fd-flute` | `7.5deg` | flute width (24 flutes) |
| `--fd-rim` | `#8B7355` | rim border colour |
| `--fd-rim-w` | `1.5px` | rim border width |
| `--fd-shadow` | `0 3px 5px rgba(0,0,0,0.35), inset 0 0 2px rgba(0,0,0,0.3)` | body shadow |
| `--fd-cap-hi` | `#FBEBCB` | cap highlight |
| `--fd-cap` | `#F5DEB3` | cap body |
| `--fd-cap-lo` | `#D8C5A7` | cap edge shade |
| `--fd-cap-edge` | `rgba(139,115,85,0.7)` | cap border |
| `--fd-cap-inset` | `9.5%` | rim width (cap inset) |
| `--fd-ink` | `#3C2F2F` | index line (and dots) |
| `--fd-scale-ink` | `var(--fd-ink)` | dots only |
| `--fd-index-top` | `14.5%` | index start from the top |
| `--fd-index-h` | `22.5%` | index length |
| `--fd-index-w` | `2.5px` | index width |
| `--fd-rot` | `0deg` | index angle (-135 to +135) |
| `--fd-turn` | `0.05s` | index transition; `0s` when the plugin already eases |
| `--fd-ease` | `ease-out` | index transition timing (1.1.0) |
| `--fd-marker` | `var(--fd-ink)` | ring marker colour (1.1.0) |
| `--fd-marker-top` | `1.5px` | ring marker start from the ring's top (1.1.0) |
| `--fd-marker-h` | `8px` | ring marker length (1.1.0) |
| `--fd-marker-w` | `3px` | ring marker width (1.1.0) |

### Exact reference override for a 90 px dial

The fallbacks are the small (50 px) dial. O-AnalogSaturation's 90 px INTENSITY dial is reproduced with:

```css
--fd-flute: 6deg; --fd-cap-inset: 7.5px; --fd-index-top: 11.5px; --fd-index-h: 18px; --fd-index-w: 3px;
--fd-shadow: 0 4px 7px rgba(0,0,0,0.35), inset 0 0 3px rgba(0,0,0,0.3);
```

## Dot scale

```
node modules/ui/fluted-dial/tools/dial-scale.js --size <px> --r <px> [--dots n] [--big px] [--small px] [--omit i,j]
node modules/ui/fluted-dial/tools/dial-scale.js --selftest
```

Prints one `<svg class="fluted-dial-scale">` line. Defaults: 11 dots from 64 px, else 7; dot radii by size (>= 80: 2.75 / 1.5; 50-79: 2.2 / 1.3; 40-49: 2 / 1.2; 30-39: 1.6 / 1; below 30: 1.4 / 0.9). `--selftest` regenerates the four reference scales (O-AnalogSaturation 90 and 50 px, O-Marimba 48 and 60 px) and fails on the first differing circle.

`--omit` (1.2.0) leaves out the listed dot indices (0 = minimum, centre = (n - 1) / 2, n - 1 = maximum); the remaining circles and the viewBox are exactly the full scale's. Use it only for a dial with something sitting directly on it: the dial keeps its class size and drops just the dots that would come within 1.0 px of the obstruction (rollout decision 9; first use O-simpleGrain's amp Attack, top dot under the ADSR toggle).

House sizes:

| Dial | `--size` / `--r` | Dots |
|---|---|---|
| O-AnalogSaturation INTENSITY | 90 / 54 | 11, 2.75 / 1.5 |
| O-Marimba OUTPUT | 60 / 36 | 7, 2.2 / 1.3 |
| O-Tapestop (seed house) | 56 / 34 | 7, 2.2 / 1.3 |
| O-AnalogSaturation DRIVE | 50 / 31.5 | 7, 2.2 / 1.3 |
| O-Marimba small | 48 / 29.5 | 7, 2 / 1.2 |
| O-Comp main | 46 / 27.5 | 7, 2 / 1.2 |
| O-Comp detector | 28 / 16.5 | 7, 1.4 / 0.9 |

The scale's top edge sits `r + big` above the dial centre, so a 56 px dial with r 34 needs 36.2 px of free space above its centre (8.2 px above its box).

## Placement

- **A, the hit element is the dial.** Put `fluted-dial` on the knob element that already has its size (O-Tapestop). The scale is centred on it.
- **A-lift, the knob lifts on hover or press** (O-Tapestop 1.7.5; every seed-house knob with a hover or press transform).
  - The hit element keeps its size, cursor, focus, data-param, the `--fd-rot` write and every handler, but not the `fluted-dial` class.
  - Its children are `.fluted-dial` (the body: `position:absolute; inset:0` plus the plugin's transition, holding the cap and the pointer), then the scale SVG LAST, so the dots paint over the body's shadow.
  - The plugin aims its state rules at the body: `.knob:hover > .fluted-dial` / `.knob:active > .fluted-dial`. The rim, cap and index lift; the dot scale never moves.
  - Keep the scale inside the hit element rather than in a wrapper around it when the plugin's JS treats the knob's parent as its cell. O-Tapestop's Alt-click capture listener uses `knob.parentElement`.
- **A-sibling, the scale beside the dial** (O-AnalogSaturation, O-Marimba, O-AnalogEQ).
  - The scale SVG is a sibling of the `.fluted-dial` element, inside a wrapper that never transforms.
  - The plugin owns the SVG's placement with a selector of at least (0,2,1) specificity, e.g. `.knob-container > svg.fluted-dial-scale`, that keeps its own `left` / `top` / size and sets `transform: none` (the module's centring would move it).
  - A hover transform on the dial then lifts the rim, cap and index and never the dots.
- **B, the dial is a child of a larger hit element.** Add `.hit > .fluted-dial { position: absolute; inset: N; }` with N = (hit size - dial size) / 2. The drawn dial and its scale shrink at the same centre; the drag area does not change (O-Comp).

**Hover / press lift.** Suite rule (2026-12-10): a lift may scale the body and cap, never the dot scale. The scale must never sit inside an element that transforms. With a lift, use A-lift, or keep the scale outside the knob as O-Marimba does. In placement B, move the scale out of `.fluted-dial` to follow it inside the hit element. (In placement A, O-Tapestop 1.7.4's whole-knob lift moved the top dot 1.8 px.) Proof: with the pointer on the dial, during the transition and after it, every `.fluted-dial-scale circle` rect equals its rest rect.

**Clearance rule.** Every dot must stay at least **1.0 px** from every caption, readout, rule, meter, panel border and control, in every language the plugin ships, at the shipping frame. If it does not, shrink the drawn dial at the same centre (placement B), keeping the hit element's size. Never move or shrink a caption to make room.

## Concentric dual dial (O-AnalogEQ)

Two parameters on one dial: the outer ring turns a ring marker, the inner cap turns its own index.

- The outer ring is `.fluted-dial` holding `.fluted-dial-pointer > .fluted-dial-marker`.
- The inner dial is a `.fluted-dial-cap` SIBLING of the ring inside the hit element, placed by `--fd-cap-inset` relative to the hit element, holding `.fluted-dial-pointer > .fluted-dial-index`.
- Each layer gets its own `--fd-rot` write (ring element, cap element); each pointer inherits from its nearest ancestor.

```html
<div class="dual-knob-container" data-param-outer="lf_freq" data-param-inner="lf_gain">
  <div class="knob-outer fluted-dial" id="lf_freq_knob">
    <div class="fluted-dial-pointer"><div class="fluted-dial-marker"></div></div>
  </div>
  <div class="knob-inner fluted-dial-cap" id="lf_gain_knob">
    <div class="fluted-dial-pointer"><div class="fluted-dial-index"></div></div>
  </div>
</div>
```

## Conversion recipes

- **Family A, seed knob** (conic segments + rotating stem, e.g. O-Tapestop): delete the knob rule's own `background`, `border` and `box-shadow` (they override the module), delete the stem rule, keep size, cursor and focus on the knob; use placement A-lift; move the knob's hover and press transforms and their transition onto `.knob > .fluted-dial`; replace the stem child with the module children; the stem's transform write becomes the `--fd-rot` write.
- **Family A-arc** (O-ReverseDelay 1.23.0: `--arc` conic value ring on `::before`, parchment cap on `::after`, short tick): remove the pseudo-element ring and cap and the tick; decide with the user whether the value arc goes (it does for vine arcs).
- **Family B, vine arc** (SVG track + `stroke-dashoffset` vine, e.g. O-Comp): the value arc is removed. Delete the descendant-svg rotation rule (it would turn the scale), the track and vine rules and the arc-length constant; replace the svg with a `.fluted-dial` child (placement B); the dash-offset write becomes the `--fd-rot` write.
- **Already fluted** (O-AnalogSaturation 2.0.4, O-Marimba 1.16.7, O-AnalogEQ 1.5.9; quick 261210-lcj):
  1. Rename the hand-port classes to the module classes; real cap / pointer / index divs replace pseudo-elements in the same paint order.
  2. Keep the reference scale SVGs' viewBox and circles verbatim and only rename the class. Do not regenerate them: `--selftest` finds them by viewBox, and a regenerated SVG gets a different viewBox.
  3. Set every geometry token in px. The % fallbacks only approximate: 9.5 % of a 47 px padding box is 4.47 px, not 4.5.
  4. Place the scale as A-sibling (above), with the page's own left / top / size and `transform: none`.
  5. Pages that centred the index with a negative margin add a scoped `transform: none; margin-left: calc(w / -2)` on `.fluted-dial-index`: pixel-snapped painting can rasterise the two centring forms differently.
  6. Set `--fd-turn` / `--fd-ease` to the page's old transition (`0s` where the index had none).
  7. Delete the page's own background / border / box-shadow on the dial and its cap, pointer, index and scale-fill rules; map the colours through `--fd-*` tokens.
  8. Prove it against settled before captures, with the unmodified page rendered in the same browser session as the candidate (captures differ between sessions).

## Pitfalls

- **Hand-built gate trees 404 the stylesheet.** A test that copies `Source/ui/public` itself (clamp checks, `serve-stub.sh`) must also copy `modules/ui/fluted-dial/css/fluted-dial.css` to `<tree>/css/fluted-dial.css`. `scripts/serve-ui.js` places it automatically from the CMake SOURCES + getResource pair.
- **CMake comments.** serve-ui.js strips `#` comment lines, but keep the comment above the SOURCES entry free of filenames and unbalanced parentheses.
- **The plugin's knob rule wins ties.** Its own `background`, `border` or `box-shadow` paints over the fluted rim; delete them.
- **Symbol name.** `juce_add_binary_data` strips hyphens: the symbol is `fluteddial_css`, never `fluted_dial_css`.
