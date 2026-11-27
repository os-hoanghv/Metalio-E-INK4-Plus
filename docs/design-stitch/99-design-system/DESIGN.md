---
name: E-Ink Paper
colors:
  surface: '#faf9f5'
  surface-dim: '#dbdad6'
  surface-bright: '#faf9f5'
  surface-container-lowest: '#ffffff'
  surface-container-low: '#f5f4f0'
  surface-container: '#efeeea'
  surface-container-high: '#e9e8e4'
  surface-container-highest: '#e3e2df'
  on-surface: '#1b1c1a'
  on-surface-variant: '#444748'
  inverse-surface: '#30312e'
  inverse-on-surface: '#f2f1ed'
  outline: '#747878'
  outline-variant: '#c4c7c7'
  surface-tint: '#5f5e5e'
  primary: '#000000'
  on-primary: '#ffffff'
  primary-container: '#1c1b1b'
  on-primary-container: '#858383'
  inverse-primary: '#c8c6c5'
  secondary: '#5e5e5e'
  on-secondary: '#ffffff'
  secondary-container: '#e4e2e2'
  on-secondary-container: '#646464'
  tertiary: '#000000'
  on-tertiary: '#ffffff'
  tertiary-container: '#1d1b1a'
  on-tertiary-container: '#868381'
  error: '#ba1a1a'
  on-error: '#ffffff'
  error-container: '#ffdad6'
  on-error-container: '#93000a'
  primary-fixed: '#e5e2e1'
  primary-fixed-dim: '#c8c6c5'
  on-primary-fixed: '#1c1b1b'
  on-primary-fixed-variant: '#474646'
  secondary-fixed: '#e4e2e2'
  secondary-fixed-dim: '#c8c6c6'
  on-secondary-fixed: '#1b1c1c'
  on-secondary-fixed-variant: '#464747'
  tertiary-fixed: '#e6e1df'
  tertiary-fixed-dim: '#cac6c3'
  on-tertiary-fixed: '#1d1b1a'
  on-tertiary-fixed-variant: '#484645'
  background: '#faf9f5'
  on-background: '#1b1c1a'
  surface-variant: '#e3e2df'
typography:
  headline-lg:
    fontFamily: Inter
    fontSize: 24px
    fontWeight: '700'
    lineHeight: 30px
    letterSpacing: -0.02em
  headline-md:
    fontFamily: Inter
    fontSize: 20px
    fontWeight: '600'
    lineHeight: 26px
    letterSpacing: -0.01em
  headline-sm:
    fontFamily: Inter
    fontSize: 17px
    fontWeight: '600'
    lineHeight: 22px
  body-reading:
    fontFamily: Literata
    fontSize: 17px
    fontWeight: '400'
    lineHeight: 27px
  body-reading-lg:
    fontFamily: Literata
    fontSize: 20px
    fontWeight: '400'
    lineHeight: 32px
  body-ui:
    fontFamily: Inter
    fontSize: 15px
    fontWeight: '400'
    lineHeight: 21px
  label-lg:
    fontFamily: Inter
    fontSize: 15px
    fontWeight: '600'
    lineHeight: 20px
  label-md:
    fontFamily: Inter
    fontSize: 13px
    fontWeight: '600'
    lineHeight: 18px
  label-sm:
    fontFamily: Inter
    fontSize: 12px
    fontWeight: '500'
    lineHeight: 16px
    letterSpacing: 0.02em
rounded:
  sm: 0.125rem
  DEFAULT: 0.25rem
  md: 0.375rem
  lg: 0.5rem
  xl: 0.75rem
  full: 9999px
spacing:
  gutter: 0.5rem
  margin: 1rem
  space-xs: 0.25rem
  space-sm: 0.5rem
  space-md: 0.75rem
  space-lg: 1rem
  space-xl: 1.5rem
---

## Brand & Style

This design system is crafted for a compact 4-inch e-ink e-reader, prioritizing calm, distraction-free reading and effortless one-handed navigation. The interface evokes the tactile clarity of printed ink on warm paper, stripping away visual noise to respect the physical constraints of e-ink displays—slow refresh rates, grayscale rendering, and susceptibility to ghosting.

The target audience consists of dedicated readers who value portability, battery longevity, and focused, eye-friendly typography over flashy animations.

The visual language combines **Minimalism** with **Bold Borders**:
- **Strict Paper Aesthetic:** Warm off-white paper surfaces paired with crisp ink-black typography and structural borders.
- **Zero-Ghosting Discipline:** Complete elimination of dark backgrounds, gradients, drop shadows, and translucent blurs.
- **Tap-First Ergonomics:** Generous, unmistakable touch targets (minimum 44px) designed for deliberate tapping rather than swiping, minimizing screen refreshes.

## Colors

The palette is strictly light-mode, engineered for maximum contrast and zero e-ink ghosting.

- **Paper Canvas (`#F7F6F2`):** The default background for all reading views and primary screens, reducing glare compared to stark white.
- **Elevated Surface (`#FFFFFF`):** Reserved for modal panels, popovers, and active cards to create clear separation without shadows.
- **Ink Black (`#111111`):** Used for all primary reading text, UI labels, icons, and 1.5px solid structural borders.
- **Muted Charcoal (`#555555`):** Used for secondary metadata such as page numbers, reading progress, timestamps, and chapter subtitles.
- **Active Fill (`#E5E5E0`):** Applied as a solid background fill for pressed, selected, or active states, paired with a 1.5px `#111111` border.

**Strict Prohibitions:** Never use dark-mode backgrounds, color gradients, or semi-transparent overlays.

## Typography

Typography is split into two distinct roles to separate immersive reading from system navigation on a compact 4-inch screen:

- **Reading Body (`Literata`):** A warm, bookish serif engineered for high-legibility digital reading. Generous line heights (`27px`–`32px`) ensure comfortable eye tracking across narrow 4-inch columns.
- **UI Controls & Headlines (`Inter`):** A crisp, utilitarian sans-serif used for all menus, buttons, metadata, and settings. Strong weight contrast (`600`–`700` for headings and labels) ensures instant scannability on grayscale displays.

All font sizes are tuned for a 4-inch handheld viewport, avoiding oversized display scales that waste vertical space.

## Layout & Spacing

The layout uses a **4-column fluid grid** tailored to a compact 4-inch portrait display.

- **Outer Margins (`1rem` / `16px`):** Provides a consistent, comfortable thumb-rest buffer around the screen perimeter, framing reading text like a printed page.
- **Grid Gutters (`0.5rem` / `8px`):** Keeps multi-column controls (such as 2-up action buttons or library grid items) tightly aligned without crowding.
- **Component Rhythm:** Internal padding uses `space-md` (`12px`) to `space-lg` (`16px`) so touch targets remain spacious while maximizing content density.
- **Tap-First Ergonomics:** Interactive rows and buttons must maintain a minimum height of `44px` regardless of text length, ensuring reliable one-handed tapping.

## Elevation & Depth

Visual hierarchy is achieved exclusively through **Bold Borders** and **Surface Contrast**, with zero reliance on shadows or blurs:

- **Base Canvas:** All primary views sit on `#F7F6F2` paper.
- **Elevated Panels & Modals:** Dialogs, bottom sheets, and popovers use a pure white `#FFFFFF` background framed by a crisp `1.5px solid #111111` border.
- **Structural Dividers:** Lists and sections are separated by `1px` or `1.5px` solid `#111111` rules rather than subtle background shifts.
- **Zero Shadows & Gradients:** Drop shadows, ambient blurs, and gradients are strictly prohibited to prevent e-ink dithering and ghosting artifacts.

## Shapes

This design system uses a **Soft (`1`)** roundedness level (`0.25rem` / `4px` base radius, `0.5rem` / `8px` for large containers). Subtle corner rounding softens the utilitarian 1.5px ink borders without introducing anti-aliasing fuzziness on e-ink panels. Circular shapes are reserved for radio buttons and pagination indicators.

## Components

All components enforce a minimum `44px` touch target height, `1.5px solid #111111` borders where outlined, and immediate `#E5E5E0` active-state fills.

- **Buttons:** Minimum `44px` height with `12px` horizontal padding. Primary buttons feature a `1.5px solid #111111` border on `#FFFFFF` (or `#111111` text on `#F7F6F2` for secondary actions). On press/active, the fill switches immediately to `#E5E5E0` with a solid `1.5px solid #111111` border.
- **Chips:** Compact filter or tag pills (`44px` tap area, `32px` visual height) with `1.5px solid #111111` borders. Selected chips use `#E5E5E0` fill and bold `Inter` `label-md` text.
- **Lists:** Full-width rows (`min-height: 48px`) separated by `1px solid #111111` dividers. Primary titles use `body-ui` (`#111111`), while secondary metadata (e.g., file size, reading time) uses `label-sm` (`#555555`).
- **Checkboxes & Radio Buttons:** `24px` visual control centered inside a `44px × 44px` tap target, drawn with `1.5px solid #111111` strokes. Checked states fill with `#111111` or `#E5E5E0` with a crisp inner mark.
- **Input Fields:** `#FFFFFF` background, `1.5px solid #111111` border, `44px` height, and `12px` horizontal padding. Focus states thicken or double-emphasize the `#111111` border without colored glows.
- **Cards:** `#FFFFFF` surface with `1.5px solid #111111` border and `12px`–`16px` internal padding. Used for book library items and quick-settings tiles.
- **Page Turn Tap Zones:** Invisible full-height left (`25%` width) and right (`75%` width) tap zones in reading mode, prioritizing effortless single-tap page turns over swipe gestures.
- **Reading Progress Bar:** A crisp `4px` high horizontal track (`#E5E5E0`) filled with solid `#111111`, paired with `label-sm` (`#555555`) page/percentage metadata.