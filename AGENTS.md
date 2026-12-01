# Working on Liquid Color

Use the Ponytail development skill when choosing how to implement a change. Trace the existing painting and test paths first. Extend an existing physical model when it can reproduce the new reference case. Introduce a dependency or abstraction when a concrete requirement justifies it. [Ponytail skill, pinned revision](https://github.com/DietrichGebert/ponytail/blob/ebd8654c2c627f721eb8f9c0d1bd4090a29f9e10/skills/ponytail/SKILL.md)

Work on `main`. Keep proposed behavior, acceptance scenarios and tasks in OpenSpec. Keep the simulation in portable C, expose artist-editable behavior in loose Lua files, and distribute assets alongside the application. Unit coverage and automated painting-session tests are specified in the [implementation plan](docs/implementation-plan.md).
