# ModernNotes {VERSION}

Released: {DATE}

<!--
Replace every {PLACEHOLDER}. Keep the notes factual: list only changes that
are present in the tagged commit. Do not claim that an installer or package was
tested on a platform where it was not. Attach the SHA-256 checksums from the
release artifacts.
-->

## Highlights

- {ONE_OR_TWO_SENTENCE_SUMMARY}

## Added

- {FEATURE_OR_ARTIFACT}

## Changed

- {BEHAVIOUR_OR_DOCUMENTATION_CHANGE}

## Fixed

- {BUG_FIX}

## Release artifacts

| Platform | Artifact | Notes |
| --- | --- | --- |
| Windows 10/11 x64 | `ModernNotes-Setup-x64.exe` | Per-user installer with Start Menu shortcut and uninstaller |
| Windows 10/11 x64 | `ModernNotes-{VERSION}-win64.zip` | Portable folder; no installation required |
| Linux x86_64 | `ModernNotes-{VERSION}-x86_64.AppImage` | Self-contained AppImage built by CI |
| Debian 13 x86_64 | `ModernNotes-{VERSION}-linux-amd64.deb` | Uses distribution Qt 6 packages |
| Fedora 43 x86_64 | `ModernNotes-{VERSION}-linux-x86_64.rpm` | Uses distribution Qt 6 packages |
| All platforms | `SHA256SUMS.txt` | SHA-256 checksums generated from the final release assets |

## Checksums

```text
{SHA256SUMS}
```

## Upgrade notes

- {DATABASE_MIGRATION_OR_SETTINGS_CHANGE}
- Existing notes remain in the local application-data directory. The uninstaller
  does not delete user data.

## Known issues

- {KNOWN_ISSUE_OR_NONE}

## Thanks

Thanks to everyone who reported issues, reviewed translations or contributed
code to this release.
