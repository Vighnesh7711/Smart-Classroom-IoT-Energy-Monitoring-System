---
version: alpha
name: Mode-Analytics-design-analysis
description: A data-team marketing surface anchored on a deep forest-green canvas, broken up by big, generously-rounded lime-green "blob" cards and an editorial serif voice. The brand carries most of its energy in two places — a warm serif display face for headlines (set in sentence case, never shouting) and an unmistakable chartreuse-lime accent (`{colors.primary}`) that shows up as the logo mark, card surfaces, and a giant M-shaped cutout used as a signature brand mark. Corners are almost never sharp; pill buttons and oversized card radii give the whole system a soft, hand-drawn feel that contrasts with the "serious BI tool" subject matter.

colors:
  primary: "#c8f06a"
  primary-strong: "#78c61a"
  ink: "#033f2d"
  body: "#d7dbd6"
  body-strong: "#edf2e3"
  muted: "#749763"
  hairline: "#265734"
  hairline-strong: "#1c4a35"
  canvas: "#033f2d"
  surface-card: "#296f2c"
  surface-elevated: "#0e2e21"
  surface-soft: "#0e2e21"
  surface-cream: "#edf2e3"
  on-primary: "#033f2d"
  on-dark: "#edf2e3"
  chart-bar-light: "#c8f06a"
  chart-bar-dark: "#0e2e21"
  warning: "#f4b400"
  success: "#78c61a"

typography:
  display-xl:
    fontFamily: "ModeSerifDisplay, Fraunces, Georgia, serif"
    fontSize: 64px
    fontWeight: 500
    lineHeight: 1.08
    letterSpacing: 0
  display-lg:
    fontFamily: "ModeSerifDisplay, Fraunces, Georgia, serif"
    fontSize: 44px
    fontWeight: 500
    lineHeight: 1.12
    letterSpacing: 0
  display-md:
    fontFamily: "ModeSerifDisplay, Fraunces, Georgia, serif"
    fontSize: 34px
    fontWeight: 500
    lineHeight: 1.15
    letterSpacing: 0
  display-sm:
    fontFamily: "ModeSerifDisplay, Fraunces, Georgia, serif"
    fontSize: 26px
    fontWeight: 500
    lineHeight: 1.2
    letterSpacing: 0
  title-lg:
    fontFamily: "ModeSans, Inter, sans-serif"
    fontSize: 20px
    fontWeight: 600
    lineHeight: 1.3
    letterSpacing: 0
  title-md:
    fontFamily: "ModeSans, Inter, sans-serif"
    fontSize: 17px
    fontWeight: 600
    lineHeight: 1.4
    letterSpacing: 0
  title-sm:
    fontFamily: "ModeSans, Inter, sans-serif"
    fontSize: 15px
    fontWeight: 600
    lineHeight: 1.4
    letterSpacing: 0
  label-uppercase:
    fontFamily: "ModeSans, Inter, sans-serif"
    fontSize: 12px
    fontWeight: 700
    lineHeight: 1.3
    letterSpacing: 1px
  body-md:
    fontFamily: "ModeSans, Inter, sans-serif"
    fontSize: 16px
    fontWeight: 400
    lineHeight: 1.55
    letterSpacing: 0
  body-sm:
    fontFamily: "ModeSans, Inter, sans-serif"
    fontSize: 14px
    fontWeight: 400
    lineHeight: 1.5
    letterSpacing: 0
  caption:
    fontFamily: "ModeSans, Inter, sans-serif"
    fontSize: 12px
    fontWeight: 400
    lineHeight: 1.4
    letterSpacing: 0.2px
  button:
    fontFamily: "ModeSans, Inter, sans-serif"
    fontSize: 15px
    fontWeight: 600
    lineHeight: 1
    letterSpacing: 0
  nav-link:
    fontFamily: "ModeSans, Inter, sans-serif"
    fontSize: 15px
    fontWeight: 500
    lineHeight: 1.4
    letterSpacing: 0

rounded:
  none: 0px
  sm: 8px
  md: 16px
  lg: 32px
  xl: 48px
  full: 9999px

spacing:
  xxs: 4px
  xs: 8px
  sm: 12px
  md: 20px
  lg: 32px
  xl: 48px
  xxl: 80px
  section: 120px

components:
  button-primary:
    backgroundColor: "{colors.surface-cream}"
    textColor: "{colors.ink}"
    typography: "{typography.button}"
    rounded: "{rounded.full}"
    padding: 14px 28px
    height: 48px
  button-primary-dark:
    backgroundColor: "{colors.canvas}"
    textColor: "{colors.on-dark}"
    typography: "{typography.button}"
    rounded: "{rounded.full}"
    padding: 14px 28px
    height: 48px
  button-outline:
    backgroundColor: transparent
    textColor: "{colors.on-dark}"
    typography: "{typography.button}"
    rounded: "{rounded.full}"
    padding: 14px 28px
    height: 48px
  button-nav-outline:
    backgroundColor: transparent
    textColor: "{colors.ink}"
    typography: "{typography.button}"
    rounded: "{rounded.full}"
    padding: 10px 22px
    height: 42px
  top-nav:
    backgroundColor: "{colors.surface-cream}"
    textColor: "{colors.ink}"
    typography: "{typography.nav-link}"
    rounded: "{rounded.xl}"
    height: 90px
  hero-headline-card:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.ink}"
    typography: "{typography.display-xl}"
    rounded: "{rounded.lg}"
    padding: 40px
  hero-chart-card:
    backgroundColor: "{colors.surface-card}"
    textColor: "{colors.on-dark}"
    typography: "{typography.caption}"
    rounded: "{rounded.lg}"
    padding: 24px
  feature-panel-card:
    backgroundColor: "{colors.surface-cream}"
    textColor: "{colors.ink}"
    typography: "{typography.display-md}"
    rounded: "{rounded.xl}"
    padding: 40px
  feature-panel-card-dark:
    backgroundColor: "{colors.canvas}"
    textColor: "{colors.on-dark}"
    typography: "{typography.display-md}"
    rounded: "{rounded.xl}"
    padding: 40px
  mini-tool-card:
    backgroundColor: "{colors.surface-elevated}"
    textColor: "{colors.on-dark}"
    rounded: "{rounded.md}"
    padding: 16px
  testimonial-card:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.ink}"
    typography: "{typography.title-lg}"
    rounded: "{rounded.xl}"
    padding: 48px
  capability-tile:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.ink}"
    typography: "{typography.title-sm}"
    rounded: "{rounded.lg}"
    padding: 24px
  capability-band:
    backgroundColor: "{colors.primary-strong}"
    textColor: "{colors.ink}"
    typography: "{typography.display-md}"
    rounded: "{rounded.none}"
    padding: 80px
  stack-layer-icon:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.ink}"
    rounded: "{rounded.md}"
  logo-strip:
    backgroundColor: "{colors.surface-card}"
    textColor: "{colors.on-dark}"
    typography: "{typography.label-uppercase}"
    padding: 64px
  cta-m-mark:
    backgroundColor: "{colors.canvas}"
    textColor: "{colors.on-dark}"
    typography: "{typography.display-lg}"
    rounded: "{rounded.none}"
    padding: 96px
  footer:
    backgroundColor: "{colors.canvas}"
    textColor: "{colors.muted}"
    typography: "{typography.body-sm}"
    padding: 80px
  category-link:
    backgroundColor: transparent
    textColor: "{colors.primary}"
    typography: "{typography.label-uppercase}"
    padding: 6px 0
---

## Overview

Mode's marketing surface sits on a deep forest-green canvas (`{colors.canvas}` — #033f2d) that never turns fully black and never turns light — every section is a shade of green, shifting between three fixed steps (`{colors.canvas}`, `{colors.surface-card}`, `{colors.primary-strong}`) rather than alternating dark/light bands the way most SaaS marketing sites do. On top of that canvas, the system drops big, deliberately imperfect "blob" cards in a bright chartreuse-lime (`{colors.primary}` — #c8f06a) with heavily rounded, asymmetric corners — the headline card in the hero is a rounded rectangle with one corner pulled out to tuck around a product photo, not a clean box. Headlines are set in a warm editorial serif at a moderate weight, always sentence case, which reads as approachable and human against the technical subject matter (BI, SQL, data pipelines). Body copy and UI chrome switch to a plain grotesk sans. The result feels like a design tool or newsletter more than an enterprise dashboard vendor.

**Key Characteristics:**
- Three-step green canvas system — `{colors.canvas}` (page floor), `{colors.surface-card}` (secondary bands like the customer-logo strip), `{colors.primary-strong}` (the most saturated band, reserved for the "Beyond BI" capability section). No section is ever off-white or black.
- `{colors.primary}` lime is the system's signature surface color, not just an accent — it fills the hero headline card, the testimonial card, capability tiles, and the wordmark. It reads more like a "canvas within the canvas" than a CTA color.
- Headlines set in a warm serif (`{typography.display-xl}` / `{typography.display-lg}`) in sentence case — never uppercase, unlike most enterprise marketing type. The serif is the brand's single biggest differentiator from typical SaaS sans-only systems.
- Corners are almost never sharp. Cards run `{rounded.lg}`–`{rounded.xl}` (32–48px), buttons and nav pills run `{rounded.full}`. Sharp `{rounded.none}` corners appear only inside the full-bleed capability band and the M-mark CTA section.
- A giant negative-space "M" cutout (`{component.cta-m-mark}`) closes the page before the footer — the system's one true decorative signature element, equivalent to a wordmark blown up to section scale.
- Photography (the only non-illustrated imagery) is cropped into the same rounded-corner card language as the rest of the UI — photos never run full-bleed edge-to-edge the way BMW-style automotive photography would.

## Colors

### Brand & Accent
- **Primary** (`{colors.primary}` — #c8f06a): The system's signature surface color — a bright chartreuse-lime. Used as the hero headline card fill, testimonial card fill, capability tiles, and the "Mode" wordmark. Functions as a second canvas color as much as an accent.
- **Primary Strong** (`{colors.primary-strong}` — #78c61a): A more saturated, slightly deeper lime used as a full-bleed section background (the "Beyond BI as you know it" band) — reserved for exactly one section per page so it reads as a moment of emphasis, not a repeating pattern.
- **Ink** (`{colors.ink}` — #033f2d): Same hex as `{colors.canvas}`. Used as the text/headline color whenever type sits on a light surface (lime cards, cream nav) — the brand's dark green does double duty as both page floor and ink.

### Surface
- **Canvas** (`{colors.canvas}` — #033f2d): The default page floor. A deep, slightly warm forest green rather than true black.
- **Surface Card** (`{colors.surface-card}` — #296f2c): A mid-toned green used for the customer-logo strip, testimonial section background, and the small chart/tool cards nested inside the hero.
- **Surface Elevated** (`{colors.surface-elevated}` — #0e2e21): A darker, near-black green used for small nested UI mockups (the SQL editor screen, the chart card inside the hero) — reads as "device chrome" against the lighter greens around it.
- **Surface Soft** (`{colors.surface-soft}` — #0e2e21): Same value as `{colors.surface-elevated}` — used interchangeably for dark inset panels.
- **Surface Cream** (`{colors.surface-cream}` — #edf2e3): The system's only truly light surface — used for the top nav bar and one product-mockup card ("Made for your data team"). Appears sparingly, which makes it feel like a UI-chrome color rather than a marketing surface.

### Hairlines & Borders
- **Hairline** (`{colors.hairline}` — #265734): Estimated 1px/2px border tone for outline buttons and card strokes on dark surfaces — sampled from the darker edge pixels around button outlines; true value may sit a step lighter or darker depending on anti-aliasing.
- **Hairline Strong** (`{colors.hairline-strong}` — #1c4a35): A darker estimated variant for stroke-on-stroke situations (outline button sitting on `{colors.surface-card}` rather than `{colors.canvas}`).

### Text
- **On Dark** (`{colors.on-dark}` — #edf2e3): Primary body and headline color for type sitting on any of the three green canvas steps.
- **Body** (`{colors.body}` — #d7dbd6): A very slightly dimmer off-white, estimated for secondary/longer-form paragraph copy — the hero subhead and body text samples came back close enough to `{colors.on-dark}` that these two tokens are likely the same color in production; kept separate here in case secondary copy is intentionally dimmed.
- **Body Strong** (`{colors.body-strong}` — #edf2e3): Same value as `{colors.on-dark}` — emphasized body copy doesn't shift color, only weight.
- **Muted** (`{colors.muted}` — #749763): A sage-green used for de-emphasized text — footer link labels, muted captions, secondary metadata.

### Semantic
- **Warning** (`{colors.warning}` — #f4b400): Not observed in this screenshot; carried over as a reasonable estimate for form/alert states, consistent with common product patterns.
- **Success** (`{colors.success}` — #78c61a): Reuses `{colors.primary-strong}` — no distinct success color was observed, so the nearest saturated brand green stands in.

## Typography

### Font Family
The headline face is a warm, moderate-contrast serif — rounded terminals, generous x-height, closer to an editorial magazine face than a classic BI-dashboard sans. It could not be identified with certainty from a static screenshot (no font-loading metadata available), so it's named as a placeholder `ModeSerifDisplay` here. **Fraunces** is the closest widely-available open-source substitute — it shares the soft, slightly quirky serif terminals visible in "Business Intelligence" and "Clear the path from data." **Lora** is a safer, more neutral fallback if a softer serif isn't available.

Body copy, nav labels, buttons, and captions all run a plain grotesk sans, placeholder-named `ModeSans`. **Inter** is the closest open-source substitute and is used directly in the fallback stack.

The pairing is: serif at medium weight (500) for display type, sans at regular-to-semibold (400–600) for everything else. Unlike heavier "stamped" display systems, the serif here never goes above medium weight — the type voice stays soft rather than shouting.

### Hierarchy

| Token | Size | Weight | Line Height | Letter Spacing | Use |
|---|---|---|---|---|---|
| `{typography.display-xl}` | 64px | 500 | 1.08 | 0 | Hero h1 ("Business Intelligence built around data teams") |
| `{typography.display-lg}` | 44px | 500 | 1.12 | 0 | Section heads ("Clear the path from data to insights, together") |
| `{typography.display-md}` | 34px | 500 | 1.15 | 0 | Sub-section heads, CTA-band heads ("Get more from your data") |
| `{typography.display-sm}` | 26px | 500 | 1.2 | 0 | Card headline pairs ("Made for your data team") |
| `{typography.title-lg}` | 20px | 600 | 1.3 | 0 | Testimonial quote text |
| `{typography.title-md}` | 17px | 600 | 1.4 | 0 | Capability tile labels |
| `{typography.title-sm}` | 15px | 600 | 1.4 | 0 | Card sub-titles |
| `{typography.label-uppercase}` | 12px | 700 | 1.3 | 1px | Footer column headers, chart axis labels ("OUT [1]") |
| `{typography.body-md}` | 16px | 400 | 1.55 | 0 | Default paragraph copy |
| `{typography.body-sm}` | 14px | 400 | 1.5 | 0 | Footer links, fine print |
| `{typography.caption}` | 12px | 400 | 1.4 | 0.2px | Chart labels, photo/image captions |
| `{typography.button}` | 15px | 600 | 1.0 | 0 | All button labels — sentence case, no tracking |
| `{typography.nav-link}` | 15px | 500 | 1.4 | 0 | Top-nav menu items |

### Principles
Unlike many marketing systems, button and nav labels here carry **no letter-spacing and no uppercase transform** — "Try for free" and "Sign in" are set exactly as typed, in sentence case, at medium weight. The only uppercase moment in the whole system is small chart/label text (`{typography.label-uppercase}`), used at low frequency for axis labels and footer headers, not for primary UI voice.

Display type stays in sentence case throughout — headlines are proper sentences ("Clear the path from data to insights, together"), reinforcing the softer, conversational brand voice rather than a stamped/technical one.

### Note on Font Substitutes
If the true headline typeface is unavailable, **Fraunces** (variable, optical sizing "opsz" set high) at weight 500 is the closest open-source match for the warm serif seen in headlines. For body and UI text, **Inter** at 400/600 is a safe grotesk substitute. If a more neutral serif is preferred, **Lora** at 500 is a reasonable fallback with less personality than Fraunces.

## Layout

### Spacing System
- **Base unit:** 4px.
- **Tokens:** `{spacing.xxs}` 4px · `{spacing.xs}` 8px · `{spacing.sm}` 12px · `{spacing.md}` 20px · `{spacing.lg}` 32px · `{spacing.xl}` 48px · `{spacing.xxl}` 80px · `{spacing.section}` 120px.
- **Section padding (vertical):** `{spacing.section}` (120px) between major editorial bands (hero → "Clear the path" → two-card feature section → stack diagram → customer band).
- **Card internal padding:** `{spacing.xl}` (48px) for large feature/testimonial cards; `{spacing.lg}` (32px) for smaller capability tiles.
- **Capability band padding:** `{spacing.xxl}` (80px) — the full-bleed "Beyond BI" section uses noticeably more internal padding than card-based sections.
- **Gutters:** `{spacing.lg}` (32px) between cards in the two-up feature grid.

### Grid & Container
- **Max content width:** ~1280–1440px centered, with generous side margins that keep the canvas green visible as a frame around every section — content never truly bleeds edge-to-edge except the full-bleed capability band and the M-mark CTA.
- **Editorial body:** Loose two-column grid for feature sections (headline/description panel + supporting card), single-column centered for statement headlines ("Clear the path...", "The intelligence layer...").
- **Card grids:** 2-up feature cards at desktop ("Made for your data team" / "And the teams you work with"); the capability band uses an irregular tile grid (mixed 1-up/2-up tile sizes, not a strict N-column grid).
- **Footer:** 3-column link list (Explore Platform / Customer Stories / Compare Plans) at desktop, collapsing at narrower widths.

### Whitespace Philosophy
Mode leaves the green canvas visible as generous "gutter" around every rounded card — cards float on the canvas rather than tiling edge-to-edge. This is the opposite of a full-bleed photography system: the canvas color is always doing visible work, framing lime and cream cards like sticky notes on a green desk. Section-to-section rhythm alternates canvas step (`{colors.canvas}` → `{colors.surface-card}` → `{colors.primary-strong}` → `{colors.canvas}`) rather than alternating light/dark.

## Elevation & Depth

| Level | Treatment | Use |
|---|---|---|
| Flat | No shadow, no border | Body sections, top nav interior, footer |
| Card surface | Flat color fill (`{colors.primary}`, `{colors.surface-cream}`, or `{colors.surface-card}`) with large radius, no shadow | Hero headline card, feature cards, testimonial card, capability tiles |
| Nested device chrome | `{colors.surface-elevated}` fill inside a lighter card, sharper/smaller radius | SQL editor mockup, chart mini-card inside the hero |
| Photographic depth | Rounded-corner photo crop inset within the canvas | Hero product photo, testimonial headshot |

The system uses no drop shadows anywhere observed. Depth comes entirely from color-step contrast between the three canvas greens and the lime/cream card fills sitting on top of them — a card "lifts" by being a different, brighter color, not by casting a shadow.

### Decorative Depth
- **`{component.cta-m-mark}`**: A giant negative-space "M" shape cut out of a lime-green field, used as the full-bleed pre-footer CTA background. This is the system's single most distinctive non-typographic element — equivalent in role to a brand-signature stripe, but built from the wordmark itself rather than a color bar.
- **Isometric stack illustration**: A layered-card 3D illustration (five stacked rounded squares in lime/lavender/blue/pink/white, labeled Modern BI / Transformation / Warehouse / Ingestion / Raw Data) used once, mid-page, to explain the product's position in the data stack. Not a repeating pattern — a single explanatory graphic.
- **Quotation-mark glyph**: A large lime double-quote mark anchors the testimonial section, echoing the card radius language at a much larger scale.

## Shapes

### Border Radius Scale

| Token | Value | Use |
|---|---|---|
| `{rounded.none}` | 0px | The full-bleed capability band and the M-mark CTA section — the only two sharp-edged full-bleed moments in the system |
| `{rounded.sm}` | 8px | Estimated — small nested elements inside device-chrome mockups (SQL code lines, dropdown chips) |
| `{rounded.md}` | 16px | Nested tool-mockup cards (chart card, SQL editor panel) inside the hero |
| `{rounded.lg}` | 32px | Default card radius — hero headline card, capability tiles, chart card |
| `{rounded.xl}` | 48px | Largest cards — feature panels, testimonial card, top nav bar itself |
| `{rounded.full}` | 9999px | All buttons — the pill shape is the button silhouette across the entire system |

The radius hierarchy trends large and soft rather than BMW-style "sharp or circular" — Mode has almost nothing at 0px outside two full-bleed sections, and most surfaces sit at `{rounded.lg}`–`{rounded.xl}`. Exact pixel radii are estimated from visual proportion, not measured to the pixel, since screenshot compression softens corner edges.

### Photography / Imagery Geometry
The single hero photo (people at a workstation) is cropped into a rounded-corner rectangle (`{rounded.lg}`) and tucked asymmetrically into the notch of the headline card rather than floating independently — photo and headline card interlock as one shape. The testimonial headshot is a small rounded-square crop, not circular. No photography in this screenshot runs full-bleed edge-to-edge; every image sits inside the same card-radius language as the rest of the UI.

## Components

### Top Navigation

**`top-nav`** — A cream (`{colors.surface-cream}`) pill-shaped bar, not edge-to-edge — it floats with visible canvas green on both sides at wide viewports. ~90px tall, `{rounded.xl}` corners. Carries the "Mode" wordmark at left in dark green, a horizontal menu (Modern BI, Customer Stories, Compare Plans, Resources) in `{typography.nav-link}`, and a right-side cluster with a `{component.button-nav-outline}` ("Sign in") and a filled `{component.button-primary-dark}` ("Try for free").

### Buttons

**`button-primary`** — The default light-surface CTA (used when a button sits directly on the green canvas). Background `{colors.surface-cream}`, text `{colors.ink}`, fully rounded (`{rounded.full}`), padding ~14px × 28px, height 48px. Sentence-case label, no letter-spacing.

**`button-primary-dark`** — Dark-filled variant used inside the cream nav bar ("Try for free"): background `{colors.canvas}`, text `{colors.on-dark}`, same pill shape. Inverts the light/dark relationship of `{component.button-primary}` depending on what surface it sits on.

**`button-outline`** — Transparent background, `{colors.on-dark}` text and stroke, same pill shape — used for the secondary hero CTA ("Request demo") sitting directly on the green canvas.

**`button-nav-outline`** — A smaller outline pill used only inside the cream nav ("Sign in"): transparent fill, `{colors.ink}` text and stroke.

### Cards & Containers

**`hero-headline-card`** — The lime (`{colors.primary}`) rounded card carrying the hero h1 in `{typography.display-xl}`. Its silhouette is irregular — a large rounded rectangle with a notch cut into the bottom-left corner so the product photo can tuck underneath the headline rather than sitting in a separate box. Padding ~`{spacing.xl}` (40–48px).

**`hero-chart-card`** — The small dark (`{colors.surface-card}` fill, `{colors.surface-elevated}` inner chart area) mockup card in the top-right of the hero, showing a candlestick-style chart with axis labels in `{typography.caption}`. `{rounded.lg}` corners.

**`feature-panel-card`** / **`feature-panel-card-dark`** — The two large cards in the "Made for your data team" / "And the teams you work with" section. The light variant uses `{colors.surface-cream}` with dark ink text and a nested SQL-editor mockup; the dark variant uses `{colors.primary}` fill... (actual screenshot shows the right panel filled with `{colors.primary}` lime rather than canvas — treat `-dark` naming as "the second variant in the pair," not literally darker). Both run `{typography.display-sm}` headlines and `{rounded.xl}` corners, `{spacing.xl}` padding.

**`mini-tool-card`** — Small device-chrome mockups nested inside the feature panels (SQL Editor window, language-picker chip, "Faceted Combo" chart panel with a "Share" pill). Background `{colors.surface-elevated}`, `{rounded.md}` corners, tight `{spacing.md}` padding.

**`testimonial-card`** — The large lime (`{colors.primary}`) quote card on the `{colors.surface-card}` "customers lead their industries" band. Carries a quote in `{typography.title-lg}`, a headshot photo, attributee name/title, and a company logo. A large lime quotation-mark glyph sits below-left of the card as a decorative anchor. `{rounded.xl}` corners, `{spacing.xl}` padding.

**`capability-tile`** — Individual small lime (`{colors.primary}`) cards inside the "Beyond BI as you know it" band, each labeling one product capability (Ad hoc analysis, Interactive dashboards, Self serve reporting, Custom data apps, Advanced analytics) with a small icon + `{typography.title-sm}` label. Tiles are irregularly sized and interlock into a loose grid rather than a strict N-up layout.

**`capability-band`** — The full-bleed `{colors.primary-strong}` section background hosting the capability tiles and a dark (`{colors.canvas}`-filled) headline panel at left. The only full-bleed, `{rounded.none}` card-free section besides the M-mark CTA. `{spacing.xxl}` (80px) vertical padding.

**`logo-strip`** — The "Mode customers lead their industries" band. Background `{colors.surface-card}`, plain wordmark-style customer logos in a single row, `{typography.label-uppercase}` section eyebrow above the row.

### Signature Components

**`cta-m-mark`** — The full-bleed, `{rounded.none}` pre-footer CTA band: a giant lime "M" shape (echoing the wordmark) sits as a background graphic on the dark canvas, with a headline ("Get more from your data") in `{typography.display-lg}` and two pill buttons layered on top. The system's most distinctive non-typographic brand element. `{spacing.section}`-scale (96–120px) vertical padding.

**`stack-layer-icon`** — Individual layers of the isometric data-stack illustration (Modern BI / Transformation / Warehouse / Ingestion / Raw Data), each a small rounded-square color chip used as a legend marker next to its label.

### Footer

**`footer`** — Closes the page on `{colors.canvas}`. Text defaults to `{colors.muted}` (sage) with active/linked items brightening toward `{colors.primary}` on hover (estimated — no hover state captured). Three-plus-column link structure (Explore Platform / Customer Stories / Compare Plans, each with sub-groups like Core Capabilities and Features). Bottom row carries the wordmark, social icons, and legal links in `{typography.body-sm}`. Vertical padding `{spacing.xxl}` (80px).

## Do's and Don'ts

### Do
- Treat `{colors.primary}` lime as a surface color, not just a CTA accent — it's allowed to fill entire cards, not just buttons and links.
- Keep headline type in sentence case, always, in the serif display face. Uppercase is reserved for tiny label text only.
- Let the canvas green show as a visible gutter around every card. Cards float; they don't tile edge-to-edge.
- Use `{rounded.full}` on every button without exception — the pill shape is the button silhouette system-wide.
- Reserve `{rounded.none}` for the two full-bleed sections (capability band, M-mark CTA) — everywhere else, round the corners generously.
- Alternate the three canvas steps (`{colors.canvas}` → `{colors.surface-card}` → `{colors.primary-strong}`) section-to-section rather than repeating the same green twice in a row.

### Don't
- Don't set button or nav labels in uppercase or add letter-spacing — this system's UI voice is sentence-case and untracked, unlike more "machined" brand systems.
- Don't use drop shadows for elevation. Depth comes from color-step contrast only.
- Don't run photography full-bleed edge-to-edge — every image observed sits inside the same rounded-card language as the rest of the UI.
- Don't introduce a fourth canvas-green step — the system deliberately limits itself to three (`{colors.canvas}`, `{colors.surface-card}`, `{colors.primary-strong}`).
- Don't square off card corners — even the smallest nested mockup cards carry at least `{rounded.md}` (16px).

## Responsive Behavior

### Breakpoints

| Name | Width | Key Changes |
|---|---|---|
| Mobile | < 768px | Hamburger nav; hero headline card stacks above photo instead of interlocking; capability tiles stack 1-up; footer columns stack to 1 |
| Tablet | 768–1024px | Nav stays horizontal but tightens; feature-panel pair stacks to 1-up; capability tiles reflow to 2-up |
| Desktop | 1024–1440px | Full nav; 2-up feature panels; irregular capability tile grid |
| Wide | > 1440px | Same as desktop with more canvas-green gutter visible around the centered content column |

*(Breakpoint values are estimated from standard responsive conventions — no intermediate-width screenshot was available to confirm exact collapse points.)*

### Touch Targets
- `{component.button-primary}` and `{component.button-primary-dark}` render at 48px height — meets WCAG AAA.
- `{component.button-nav-outline}` is slightly smaller (~42px) — estimated, close to but possibly under the 44px minimum; worth confirming in implementation.
- Capability tiles and footer links rely on generous internal padding rather than a fixed minimum touch size.

### Collapsing Strategy
- Top nav collapses to a hamburger sheet at < 768px — estimated, not captured in this screenshot.
- The hero headline card's interlocking notch shape likely simplifies to a plain rounded rectangle on mobile, with the photo moving below rather than tucking beside the text — estimated based on typical patterns for this card shape, not confirmed.
- Capability tiles collapse from an irregular multi-size grid to a uniform 1-up stack.
- The M-mark CTA background graphic likely scales down or simplifies at narrow widths to keep the headline legible — not confirmed.

### Image Behavior
- The hero photo keeps a fixed rounded-corner aspect crop rather than expanding to full-bleed at any breakpoint.
- The isometric stack illustration and quotation-mark glyph are vector/illustration assets that should scale cleanly rather than needing multiple crop variants.

## Iteration Guide

1. Focus on ONE component at a time. Reference its YAML key (`{component.hero-headline-card}`, `{component.testimonial-card}`).
2. New components default to `{rounded.lg}` (32px). Use `{rounded.full}` for any button, `{rounded.none}` only inside a full-bleed section.
3. Variants (`-dark`, `-active`) live as separate entries in `components:`.
4. Use `{token.refs}` everywhere — never inline hex.
5. Never document hover states beyond what's estimated in Known Gaps — this analysis is single-screenshot, static-state only.
6. Display headlines stay sentence-case serif at weight 500; body stays sans at 400. Never bump body to the display face.
7. `{colors.primary}` lime is the default card surface, not a reserved "special" color — new cards should default to it unless there's a reason to use cream or a canvas step instead.
8. When in doubt about emphasis: bigger, brighter card (lime or cream) before bigger type.

## Known Gaps

- **Typeface identity**: Neither the serif display face nor the sans body face could be identified with certainty from a static screenshot — no font-loading metadata is visible in an image. Both are named as placeholders (`ModeSerifDisplay`, `ModeSans`) with `Fraunces`/`Lora` and `Inter` documented as the closest open-source substitutes respectively.
- **Border radius values**: All radius tokens (`{rounded.sm}` through `{rounded.xl}`) are visual-proportion estimates, not pixel measurements — screenshot compression and anti-aliasing make exact corner radii unreliable to measure from a raster image.
- **Hairline/border colors**: `{colors.hairline}` and `{colors.hairline-strong}` are estimated from the darker edge pixels around outline-button strokes; no clean isolated 1px border was found to sample directly, since most outline buttons sit on a busy or gradient-adjacent background.
- **Hover, focus, and active states**: Not observed — this screenshot captures only default/static states. Button hover fills, link hover colors, and any active-nav-item treatment are not documented.
- **Responsive breakpoints and collapse behavior**: No tablet- or mobile-width screenshot was provided, so all responsive behavior in this document is inferred from common patterns for this component style, not confirmed against an actual narrow-viewport capture.
- **Configurator/product-app surfaces**: This analysis covers only the marketing homepage. In-product screens (actual BI dashboards, the SQL editor at full size, account/billing UI) were not in the captured screenshot and are not documented here.
- **Color-count confidence**: `{colors.body}` and `{colors.body-strong}` sampled as visually identical to `{colors.on-dark}` in this screenshot; they're kept as separate tokens on the assumption that secondary copy is intentionally dimmed slightly in production, but this could not be confirmed from the available image.
- **Semantic colors** (`{colors.warning}`): Not present anywhere in the captured homepage; carried over as a placeholder estimate rather than a measured value.