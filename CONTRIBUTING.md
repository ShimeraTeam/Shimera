# Contributing to Shimera

Thanks for taking the time to contribute. Whether you're fixing a bug, adding a new feature, improving documentation, or just giving feedback, your contribution is valuable to the project. This guide will help you understand how to contribute effectively and ensure that your changes can be easily reviewed and merged. Small improvements are welcome as much as larger features.

## Philosophy

Shimera exists to solve a single problem: **users should need only one call to display a shader**, regardless of whether they use SFML, Raylib or pure OpenGL.

To achieve this, we follow these core principles:

- **Simplify, don't expose.** Hide low-level OpenGL and backend-specific complexity behind clean interfaces.
- **Consistency across backends.** The same code should work the same way on SFML, Raylib and OpenGL.
- **Keep interfaces minimal.** Add only what is necessary to solve the user's problem.
- **Support effect chaining.** Multiple effects should work together cleanly.
- **Care about performance.** The library should stay fast for its users' applications.
- **Document everything.** Users should easily understand how to use the library, and contributors how it works.

When you contribute, ask yourself: *Does this change make it easier for users to display shaders? Does it keep the library consistent and maintainable?*

## Before You Start

- Read the current README, the documentation, and the relevant backend or effect code before changing anything.
- Keep changes scoped to a single goal when possible.
- Open an issue first if you want to discuss a larger feature or a breaking change.

### Useful reading
- [Shimera's README](README.md) - for an overview of the project and its goals.
- [Shimera's License](LICENSE) - to understand the terms under which you are contributing.
- [Shimera contributor documentation](https://shimerateam.github.io/Docs/contributor/) - for in-depth technical details and guidelines.
- [Shimera user documentation](https://shimerateam.github.io/Docs/user/) - for examples and user-facing documentation.

If you prefer to read the docs locally, the source content lives in the [ShimeraTeam/Docs](https://github.com/ShimeraTeam/Docs) repository.

## Licensing of Contributions

Shimera is released under the **GNU General Public License v3.0** (`GPL-3.0-only`); see the [LICENSE](LICENSE) file.

By submitting a contribution (a pull request, patch, or any other form of change), you certify that:

- you wrote the contribution yourself, or otherwise have the right to submit it under the project's license;
- your contribution is provided under the terms of the GPL-3.0; and
- you grant the Shimera maintainers (the people listed in the **Maintainers** section of [AUTHORS.md](AUTHORS.md)) a perpetual, worldwide, non-exclusive, royalty-free, irrevocable license to use, reproduce, modify, sublicense and distribute your contribution, **including the right to relicense it, together with the rest of the project, under any other license in the future, whether open source or proprietary/commercial** (for example to dual-license the project as GPL-3.0 plus a commercial license, or to move it to a more permissive open-source license such as MPL-2.0).

This grant lets the project adapt its license over time and pursue dual-licensing while keeping every contribution usable. The license you grant is **non-exclusive**: you keep full copyright to your own contributions and may use them elsewhere as you wish.

### License header

Every source file (`.cpp`, `.hpp`, `.h`, `.inl`, `.slang`, `.frag`, `.vert`), including examples and shaders, must start with the standard license header:

```cpp
// SPDX-License-Identifier: GPL-3.0-only
//
// Shimera: a simple way to add visual effects without any GPU knowledge
// Copyright (C) 2025-2026 The Shimera Authors
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, version 3 of the License.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.
```

### Third-party code and shaders

Only submit code you wrote yourself. Do not copy code or shaders from other projects, tutorials or websites unless their license is compatible with the GPL-3.0 **and** you say so in the pull request. Many popular graphics sources are **not** compatible: Shadertoy shaders (CC BY-NC-SA 3.0 by default), LearnOpenGL code (CC BY-NC 4.0), and snippets published without any license. When you implement a known technique, write your own implementation and cite the paper or article it comes from in a comment.

### Authors

When your first contribution is merged, add yourself to the **Contributors** section of [AUTHORS.md](AUTHORS.md) in the same pull request.

## Branches and Commits

Branch names and commit messages are **required** to follow the [Conventional Branch](https://conventional-branch.github.io) and [Conventional Commits](https://www.conventionalcommits.org/) specifications. Pull requests that do not follow them will be asked to rename the branch or reword the commits before being merged.

### Branch naming

Name your branch `<prefix>/<short-description>`, in lowercase, with words separated by hyphens:

Examples: `feat/post-processing-bloom`, `fix/framebuffer-resize-crash`, `chore/update-docs-links`.

### Commit messages

Write every commit message in the following format:

```text
<type>(optional scope): <description>
```
Examples:

- `feat(renderer): add chromatic aberration effect`
- `fix(opengl): prevent invalid framebuffer bind`
- `docs(readme): clarify Raylib setup`

The full list of prefixes, types and the pre-commit hooks setup is described in the [Git Workflow](https://shimerateam.github.io/Docs/contributor/git_workflow.html) documentation.

## Code Style

- Follow the existing style in the file you are editing (naming, structure, comments).
- Prefer clear names and small functions.
- Keep public headers minimal and stable.
- Do not mix formatting changes with other changes in the same commit.
- If a change affects multiple backends, keep the behavior consistent across them.

> [!NOTE]
> Formatting and static analysis use [clang-format](.clang-format) and [clang-tidy](.clang-tidy), version 23 (same as the CI). The [pre-commit hooks](https://shimerateam.github.io/Docs/contributor/git_workflow.html) run them on every commit, and the lint check must pass before a pull request can be merged.

For more information on code standards and practices, see the [Coding Standards](https://shimerateam.github.io/Docs/contributor/code_standards.html) documentation.

## Testing

Run the tests before opening a pull request (`run-tests.bat` on Windows):

```bash
./run-tests.sh
```

A bug fix comes with a test that fails without the fix, and a new class or effect comes with its tests. The CI checks that the tests cover at least 80 % of `src/` and 85 % of the critical path. See the [Testing Policy](https://shimerateam.github.io/Docs/contributor/testing_policy.html) for details.

If your change affects rendering, also check it with the examples: the tests do not check pixels.

## Documentation

If you change a public API, build step, or user-facing behavior, update the README or the documentation alongside the code.

For docs work, keep the English and French versions in sync when the change applies to both.

The documentation website is maintained in [ShimeraTeam/Docs](https://github.com/ShimeraTeam/Docs) and licensed under **CC BY 4.0** (`CC-BY-4.0`), not under the GPL. Contributions to it follow that repository's own [CONTRIBUTING.md](https://github.com/ShimeraTeam/Docs/blob/main/CONTRIBUTING.md).

## Pull Requests

Good pull requests are:

- focused on one topic,
- easy to understand from the description,
- backed by a successful build or relevant test run,
- and accompanied by screenshots or logs when they help explain the change.

Please mention the backend you changed, the commands you ran, and any known limitations. Give the pull request a title in the Conventional Commits format too (for example `fix(raylib): restore texture filtering`).

## Response Times

Shimera is maintained by a small team, so please allow some time for us to get back to you. These are the delays we aim for:

| | What we do | Within |
|---|---|---|
| **Issues** | A maintainer answers, labels the issue and says whether it will be worked on. | 7 days |
| **Pull requests** | A maintainer reviews the pull request, then approves it or asks for changes. | 14 days to 1 month |

The review time of a pull request depends on its size: a small fix is usually reviewed within 14 days, while a large feature or a change touching several backends can take up to a month. If you have had no answer after these delays, feel free to leave a comment on the issue or pull request to remind us.

### Inactivity

If we ask you for more information or for changes and get no answer within 1 month, the issue or pull request may be closed. You can reopen it, or open a new one, whenever you want to pick it up again.

## Community

Be respectful and constructive in issues and reviews. Contributions should make the project easier to use, easier to maintain, or easier to understand.
