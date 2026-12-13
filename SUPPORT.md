# Support

ModernNotes is a local-first desktop note-taking application. This page explains
where to get help and what information to include.

## Read the documentation first

- [README](README.md) – features, build, deployment, data storage and known
  limitations.
- [CONTRIBUTING](CONTRIBUTING.md) – development setup, tests and translation
  workflow.
- [SECURITY](SECURITY.md) – how to report a vulnerability privately.

## Asking a question

Open a GitHub issue using the appropriate template. Include:

- ModernNotes version (visible in Settings → About).
- Operating system and version.
- Whether you use a packaged release, the portable folder or a local build.
- The exact steps that led to the problem.
- What you expected and what happened instead.
- Relevant error text or a screenshot with any private note content removed.

Never attach your real `notes.db`, backup file or note export to a public issue.
Create a minimal synthetic database if a reproduction needs one.

## Reporting a bug

Use the bug report template. A good report is reproducible on a fresh database
and includes the smallest set of steps that triggers the problem. If the issue
only appears with a particular import or backup file, describe how that file was
created rather than uploading private data.

## Requesting a feature

Use the feature request template. Explain the problem you are trying to solve and
why the current behaviour is insufficient. Large changes may need an issue
discussion before implementation.

## Translation help

Translations live in `translations/catalog.json`. If a language is incomplete,
the interface falls back to English and the language picker reports the current
coverage. To contribute strings, follow the translation section of
[CONTRIBUTING](CONTRIBUTING.md). Please do not submit machine-generated text
without reviewing it in the application.

## Platform support

The current release is developed and verified on Windows 11 with Qt 6.12.1 and
MinGW-w64. The CMake project and desktop integration files support Linux, but the
Linux build has not been verified by the maintainers. Reports from Linux users
are welcome and should state the distribution, Qt version and compiler.
