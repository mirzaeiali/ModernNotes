#!/usr/bin/env python3
"""Compile the ModernNotes translation catalog into Qt .qm files.

The application uses id-based translations (``qsTrId`` in QML and
``QCoreApplication::translate("", id)`` in C++).  Keeping the catalog in JSON
makes it easy to review, and this script emits both:

* ``resources/i18n/modernnotes_<code>.qm`` -- the binary catalog loaded at runtime
* ``translations/modernnotes_<code>.ts``    -- a Qt Linguist friendly source file
* ``resources/i18n/coverage.json``       -- honest per-language coverage data

The .qm writer follows the format implemented by Qt's QTranslator; the unit
tests load the generated files with QTranslator to verify the output.
"""

from __future__ import annotations

import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CATALOG = ROOT / "translations" / "catalog.json"
QM_DIR = ROOT / "resources" / "i18n"
TS_DIR = ROOT / "translations"

SOURCE_ROOTS = [ROOT / "qml", ROOT / "src"]
ID_PATTERNS = [
    re.compile(r'qsTrId\(\s*"((?:[^"\\]|\\.)*)"'),
    re.compile(r'trId\(QStringLiteral\("((?:[^"\\]|\\.)*)"\)\)'),
    re.compile(r'\btrId\(\s*"((?:[^"\\]|\\.)*)"'),
    re.compile(r'\btrText\(\s*"((?:[^"\\]|\\.)*)"'),
    re.compile(r'translatedText\(QStringLiteral\("((?:[^"\\]|\\.)*)"\)\)'),
]

MAGIC = bytes(
    [0x3C, 0xB8, 0x64, 0x18, 0xCA, 0xEF, 0x9C, 0x95,
     0xCD, 0x21, 0x1C, 0xBF, 0x60, 0xA1, 0xBD, 0xDD]
)

TAG_CONTEXTS = 0x2F
TAG_HASHES = 0x42
TAG_MESSAGES = 0x69
TAG_LANGUAGE = 0xA7

TAG_END = 1
TAG_TRANSLATION = 3
TAG_SOURCE_TEXT = 6
TAG_CONTEXT = 7
TAG_COMMENT = 8


def be32(value: int) -> bytes:
    return struct.pack(">I", value & 0xFFFFFFFF)


def elf_hash(text: str) -> int:
    h = 0
    for byte in text.encode("utf-8"):
        h = ((h << 4) + byte) & 0xFFFFFFFF
        g = h & 0xF0000000
        if g:
            h ^= g >> 24
        h &= ~g & 0xFFFFFFFF
    return h or 1


def qstring(text: str) -> bytes:
    """QDataStream serialisation of a non-null QString (UTF-16BE)."""
    data = text.encode("utf-16-be")
    return be32(len(data)) + data


def byte_string(text: str) -> bytes:
    data = text.encode("utf-8")
    return be32(len(data)) + data


def message_record(source: str, translation: str) -> bytes:
    record = bytearray()
    record.append(TAG_TRANSLATION)
    record += qstring(translation)
    # Comment (empty, but present so the hash matches source + "").
    record.append(TAG_COMMENT)
    record += byte_string("")
    record.append(TAG_SOURCE_TEXT)
    record += byte_string(source)
    record.append(TAG_CONTEXT)
    record += byte_string("")
    record.append(TAG_END)
    return bytes(record)


def block(tag: int, payload: bytes) -> bytes:
    return bytes([tag]) + be32(len(payload)) + payload


def build_qm(code: str, entries: dict[str, str]) -> bytes:
    messages = bytearray()
    offsets: list[tuple[int, int]] = []

    for source in sorted(entries):
        translation = entries[source]
        if not translation:
            continue
        offsets.append((elf_hash(source), len(messages)))
        messages += message_record(source, translation)

    offsets.sort()

    offset_payload = bytearray()
    for digest, position in offsets:
        offset_payload += be32(digest) + be32(position)

    parts = [MAGIC]
    parts.append(block(TAG_LANGUAGE, code.encode("utf-8")))
    parts.append(block(TAG_HASHES, bytes(offset_payload)))
    parts.append(block(TAG_MESSAGES, bytes(messages)))
    return b"".join(parts)


def xml_escape(text: str) -> str:
    return (text.replace("&", "&amp;").replace("<", "&lt;")
                .replace(">", "&gt;").replace('"', "&quot;"))


def build_ts(code: str, entries: dict[str, str], keys: list[str]) -> str:
    lines = [
        '<?xml version="1.0" encoding="utf-8"?>',
        "<!DOCTYPE TS>",
        f'<TS version="2.1" language="{code}">',
        "<context>",
        "<name>ModernNotes</name>",
    ]
    for key in keys:
        value = entries.get(key, "")
        lines.append(f'    <message id="{xml_escape(key)}">')
        if value:
            lines.append(f"        <translation>{xml_escape(value)}</translation>")
        else:
            lines.append('        <translation type="unfinished"></translation>')
        lines.append("    </message>")
    lines += ["</context>", "</TS>", ""]
    return "\n".join(lines)


def scan_source_keys() -> set[str]:
    found: set[str] = set()
    for root in SOURCE_ROOTS:
        for path in root.rglob("*"):
            if path.suffix not in {".qml", ".cpp", ".h"}:
                continue
            text = path.read_text(encoding="utf-8", errors="replace")
            for pattern in ID_PATTERNS:
                for match in pattern.finditer(text):
                    found.add(bytes(match.group(1), "utf-8").decode("unicode_escape")
                              if "\\" in match.group(1) else match.group(1))
    return found


PLACEHOLDER = re.compile(r"%[0-9]")


def validate_placeholders(keys: list[str],
                          languages: dict[str, dict[str, str]]) -> list[str]:
    """Reject translations whose %1/%2 placeholders do not match the source.

    A Persian or Arabic digit after ``%`` looks valid to a translator but is not
    understood by ``QString::arg``.  Catching that here prevents a runtime
    "argument missing" warning and a broken label.
    """
    problems: list[str] = []
    for key in keys:
        expected = sorted(PLACEHOLDER.findall(key))
        if not expected:
            continue
        for code, entries in sorted(languages.items()):
            value = entries.get(key)
            if not value:
                continue
            actual = sorted(PLACEHOLDER.findall(value))
            if actual != expected:
                problems.append(
                    f"{code}: {key!r} expects {expected}, has {actual} -> {value!r}")
    return problems


def main() -> int:
    if not CATALOG.exists():
        print(f"Missing catalog: {CATALOG}", file=sys.stderr)
        return 1

    data = json.loads(CATALOG.read_text(encoding="utf-8"))
    keys: list[str] = sorted(set(data.get("keys", [])) | scan_source_keys())
    languages: dict[str, dict[str, str]] = data["translations"]

    problems = validate_placeholders(keys, languages)
    if problems:
        print(f"Placeholder validation failed ({len(problems)} messages):",
              file=sys.stderr)
        for problem in problems:
            print(f"  {problem}", file=sys.stderr)
        return 1

    QM_DIR.mkdir(parents=True, exist_ok=True)
    TS_DIR.mkdir(parents=True, exist_ok=True)

    coverage = {"total": len(keys), "languages": {}}
    for code, entries in sorted(languages.items()):
        # Only keep known keys so a stale catalog entry cannot silently ship.
        filtered = {key: value for key, value in entries.items() if key in keys and value}
        qm = build_qm(code, filtered)
        (QM_DIR / f"modernnotes_{code}.qm").write_bytes(qm)
        (TS_DIR / f"modernnotes_{code}.ts").write_text(
            build_ts(code, filtered, keys), encoding="utf-8")
        translated = len(filtered)
        coverage["languages"][code] = {
            "translated": translated,
            "coverage": round(translated * 100.0 / len(keys), 1) if keys else 0.0,
        }
        print(f"{code:6} {translated:4}/{len(keys):4}  {qm.__len__():6} bytes")

    (QM_DIR / "coverage.json").write_text(
        json.dumps(coverage, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
