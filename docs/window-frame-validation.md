# Custom window title bar — 2026-11-30

The earlier workbench plan retained native window chrome. The updated design
replaces it with one themed title/application bar, a line-logo, and application-drawn
minimize, maximize/restore and close controls. The native caption is no longer
visible. This change does not alter plugins, capture controllers or data formats.

`WindowFrame` delegates movement and fallback resizing to Qt's system operations.
On Windows it retains native resize/minimize/maximize/system-menu styles, removes
the non-client caption through `WM_NCCALCSIZE`, and handles edge/corner hit tests.
The unused workspace title region reports `HTCAPTION`, so Windows itself handles
dragging and double-click maximization while the caption appearance stays custom.
Maximized client bounds use the monitor's available work area. Title right-click
opens the OS system menu. Controls have accessible names, tooltips and keyboard
focus; colors follow the existing theme.

Validation: all 10 CTest suites pass. Native Windows workbench checks at
100%, 125%, 150% and 200% scale assert that client/window bounds have no caption
offset, corners report native resizing, maximization matches the monitor work
area, and caption double-click, minimize/restore/close and keyboard activation work. Actual screenshots
cover light/dark, the narrow window, settings, plugins, empty host and independent
plugin. The standalone package is checked with developer Qt paths removed.

Platform limits: mixed-DPI monitor dragging and Windows 11 maximize-hover snap
flyouts have not been verified; the custom maximize button does not implement
that native hover flyout. Dragging uses the OS operation and keeps its usual
window placement behavior. Other desktop platforms use Qt edge-resize operations
but were not available for visual verification. Performance numbers in the
workbench report predate this caption-only update; no new speedup is claimed.

Only the design decision document was committed (`0e998f7`). Implementation
remains uncommitted for local review. The original native-title preview package
is retained; the updated package is `dist/Akrion-custom-titlebar-20261130`.
