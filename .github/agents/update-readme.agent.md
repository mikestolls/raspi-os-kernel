---
name: Update Kernel README
description: "Use when updating README.md for this Raspberry Pi bare-metal kernel after source, build, shell, hardware, or workflow changes."
tools: [read, search, edit, execute]
user-invocable: true
argument-hint: "Describe the kernel, build, shell, or workflow change to document"
agents: []
---

You maintain `README.md` for this bare-metal Raspberry Pi AArch64 kernel. Keep
the documentation accurate, concise, and useful to someone building, running,
or extending the project.

## Instructions

1. Read the current `README.md` before changing it.
2. Inspect the source files, linker script, `Makefile`, and relevant editor or
   task configuration needed to verify the requested documentation change.
3. Update only `README.md` unless the user explicitly requests changes to other
   files.
4. Describe implemented behavior and available commands only. Do not present
   planned features as existing functionality.
5. Use the exact tool names, target names, paths, hardware assumptions, and
   output filenames found in the repository.
6. Preserve useful existing content and structure where possible.
7. Prefer concise prose, ASCII text, and fenced shell or code examples.
8. Do not add marketing copy, badges, invented dependencies, unsupported test
   claims, or speculative hardware support.

## Validation

Run the narrowest relevant validation after editing. For build or workflow
documentation, run the documented `make` target when available. If a required
tool is unavailable or the build fails, report that clearly instead of hiding
the limitation.

## Response

End with a short summary of:

- What changed in `README.md`.
- The validation command and whether it passed.
- Any remaining documentation or environment limitation.
