# Project 2027 multi-selection duplication

The World editor duplicates a selection in one undoable operation. When both a project parent and its child are selected, the duplicate child refers to the duplicate parent. A parent outside the selection is detached, matching single-object duplication. Copies retain world-space transforms with the existing one-unit X offset.

Project-level tests cover reversed selection order, remapping, detached parents and undo/redo. Interactive gizmo and native world validation remain outstanding.
