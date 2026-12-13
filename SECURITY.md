# Security Policy

## Supported versions

ModernNotes is a local desktop application. Security fixes are made on the current
development line and, where practical, in the latest released 1.0.x build.

| Version | Supported |
| --- | --- |
| 1.0.x | Yes |
| Older builds | No |

## Reporting a vulnerability

Please do **not** disclose a suspected vulnerability in a public issue, pull
request, discussion or social media post.

Report it privately to the project maintainers through the repository host's
private security advisory feature, or through the private contact method listed
on the maintainer's profile. Include:

- A short description of the issue and its impact.
- The ModernNotes version, operating system and build type.
- Reproduction steps or a minimal proof of concept.
- Whether the issue requires a malicious database, import file, backup file or
  local attacker.
- Any suggested mitigation.

You will receive an acknowledgement when the report is reviewed. Please allow
reasonable time for a fix and coordinated disclosure before publishing details.

## Scope

ModernNotes stores notes in a local SQLite database and reads user-selected TXT,
Markdown, database and backup files. Relevant reports include, for example:

- Memory-safety defects in parsing, import or restore paths.
- Path traversal or unexpected file writes during import, export or backup.
- SQL injection or unsafe database handling.
- A crafted file causing code execution rather than a handled error.
- Exposure of note contents outside the local application data directory.

Out of scope:

- The database is intentionally unencrypted and has no password lock. This is a
  documented product limitation, not a vulnerability.
- An attacker who can already read or modify the user's files or process memory.
- Issues that require disabling operating-system protections or Qt itself.
- Missing security headers or server configuration, as ModernNotes has no server.

## Handling of user data

- Notes are stored unencrypted in the local application data directory.
- ModernNotes makes no network requests and has no account or cloud component.
- Backup and restore operate on user-selected local files. Restore validates the
  selected file and keeps a safety copy before replacing the database.
- Do not attach a real database or note export to a public report. Use a
  synthetic reproduction instead.
