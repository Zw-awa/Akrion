# Akrion workbench design

Status: accepted direction, 2026-11-30. This document specifies the intended
behavior; it is not a claim that every item is already implemented.

## Purpose and boundaries

Make routine embedded debugging approachable and let experienced users assemble
their own tools. Useful defaults are removable plugins, using the same public
interfaces as independent extensions. Removing every functional plugin leaves
a usable host with installation, settings and diagnostics.

Retain Qt Quick/C++ and trusted local native plugins. Install, uninstall and
enablement changes take effect after restart. Do not add a marketplace, scripting
runtime, hot unloading, free docking or floating tool windows in this revision.
Preserve existing experiments and user settings.

## Workspace

Use a compact title/application bar, narrow navigation rail, one selected tool
sidebar, central main-panel tabs and a fixed-height diagnostic status bar.
The default selection is serial acquisition and waveform inspection, without
automatically starting a demo. The shell uses panel metadata rather than names
of particular business plugins.

Tool and channel sidebars start at 272 and 224 logical pixels. Allow resizing
and folding; persist widths, selection and visibility by stable plugin/panel
keys. In narrow windows fold the channel inspector first, keeping it accessible
through an explicit action. Provide Reset layout. Hiding or changing panels
must not recreate acquisition controllers or interrupt recording.

## Appearance and window frame

Default to light; offer dark and follow-system modes with immediate application
and persistence under AKRION_HOME. Share colors, system Chinese typography,
monospaced data readouts, fine-line icons, compact controls and visible keyboard
focus through an optional public QML appearance module.

Use neutral gray/white in light mode and restrained gray/blue in dark mode.
Avoid decorative cards, large gradients and continuous animation. Themes cover
plot grids, cursors, markers, controls, dialogs, menus and scrollbars.

**Updated window decision:** draw the title area and minimize, maximize/restore
and close controls in the application's theme. This supersedes the earlier
choice to keep the native title bar. Keep normal desktop behavior: title dragging,
double-click maximize/restore, edge/corner resizing, taskbar access, keyboard
operation and maximization within the available desktop. Delegate interactive
movement/resizing to the platform rather than implementing position arithmetic.

## Plugin contract

API 2 panels declare stable ID, title, icon, Tool/Main placement, ordering, QML
entry and controller. Retain preferences for uninstalled plugins. Reject old
API binaries clearly before activation; rebuilding plugins does not change
experiment schemas. Official plugins adopt the shared appearance controls;
third-party rendering may opt in.

## Validation and delivery

Preserve earlier parsing, storage, algorithm, waveform and lifecycle coverage.
Add theme persistence, stable panel identity, retained instances, layout recovery,
old-API rejection and custom-window interaction checks. Exercise default, empty
and independent-plugin profiles with the actual Windows graphics backend.

Check narrow windows and 100/125/150/200 percent scale, recording actual sizes
when the desktop constrains them. Report unsupported hardware/platform checks
explicitly. Compare identical processing and drawing loads; record throughput,
gaps, memory and event-loop response without hiding earlier regressions.

Deliver a local runnable package and preserve a pre-change backup. Keep commits
small and reviewable; do not mix unrelated work or publish without authorization.
