# bananad's sfwbar fork

Based on [LBCrion/sfwbar](https://github.com/LBCrion/sfwbar) `main` (4a074796), GPL-3.0.

On top of upstream:

- Fix: bar `edge` and alignment were registered before their types existed, and
  `valign` shared `halign`'s property id.
- Pins match window app_ids ignoring case.
- Clicking a group cycles through its windows; `.minimized` class on groups.
- `show_when = "maximized" | "windowed"` on a bar: swap bars without restarting.

Pinned apps use upstream's `pins = "app_id", ...`.

Install: `./rice/install.sh` (needs git, meson, ninja and base-devel).
