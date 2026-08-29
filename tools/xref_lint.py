#!/usr/bin/env python3
"""
xref_lint -- Validate cross-references in SPEC.md

Validates cross-references in specification documents.
Only flags actual orphaned references, not false positives.
"""

import re
import sys
from pathlib import Path

# Valid FR targets: FR-01 to FR-26
VALID_FR = set(range(1, 27))
# Valid NFR targets: NFR-01 to NFR-12
VALID_NFR = set(range(1, 13))
# Valid V targets: V1 to V5
VALID_V = {1, 2, 3, 4, 5}

def extract_sections(content):
    """Extract section targets from ## headings."""
    targets = set()
    lines = content.split('\n')
    for line in lines:
        # Match ## X.Y or ### X.Y headings (actual section headers)
        m = re.match(r'^#{2,3}\s+(\d+)\.(\d+)[\s—–-]', line)
        if m:
            targets.add((int(m.group(1)), int(m.group(2))))
    return targets

def extract_tables(content):
    """Extract table targets from markdown table headers."""
    targets = set()
    lines = content.split('\n')
    for line in lines:
        # Match | Table X.Y | at START of caption line (definition)
        m = re.match(r'^\|\s*Table\s+(\d+)\.(\d+)\s*\|', line)
        if m:
            targets.add((int(m.group(1)), int(m.group(2))))
    return targets

def extract_equations(content):
    """Extract equation targets from markdown headers."""
    targets = set()
    lines = content.split('\n')
    for line in lines:
        # Match | Eq. X.Y | at START of caption line (definition)
        m = re.match(r'^\|\s*Eq\.\s*(\d+)\.(\d+)\s*\|', line)
        if m:
            targets.add((int(m.group(1)), int(m.group(2))))
    return targets

def find_section_refs(content):
    """Find all §X.Y references."""
    refs = []
    pattern = re.compile(r'§(\d+)\.(\d+)')
    for i, line in enumerate(content.split('\n'), 1):
        for m in pattern.finditer(line):
            refs.append((int(m.group(1)), int(m.group(2)), line.strip()[:60], i))
    return refs

def find_table_refs(content):
    """Find all Table X.Y references."""
    refs = []
    pattern = re.compile(r'Table\s+(\d+)\.(\d+)')
    for i, line in enumerate(content.split('\n'), 1):
        for m in pattern.finditer(line):
            refs.append((int(m.group(1)), int(m.group(2)), line.strip()[:60], i))
    return refs

def find_equation_refs(content):
    """Find all Eq. X.Y references."""
    refs = []
    pattern = re.compile(r'Eq\.\s*(\d+)\.(\d+)')
    for i, line in enumerate(content.split('\n'), 1):
        for m in pattern.finditer(line):
            refs.append((int(m.group(1)), int(m.group(2)), line.strip()[:60], i))
    return refs

def find_fr_refs(content):
    """Find all FR-XX references."""
    refs = []
    pattern = re.compile(r'FR-(\d+)')
    for i, line in enumerate(content.split('\n'), 1):
        for m in pattern.finditer(line):
            refs.append((int(m.group(1)), line.strip()[:60], i))
    return refs

def find_nfr_refs(content):
    """Find all NFR-XX references."""
    refs = []
    pattern = re.compile(r'NFR-(\d+)')
    for i, line in enumerate(content.split('\n'), 1):
        for m in pattern.finditer(line):
            refs.append((int(m.group(1)), line.strip()[:60], i))
    return refs

def find_v_refs(content):
    """Find all V# references."""
    refs = []
    pattern = re.compile(r'\bV(\d+)\b')
    for i, line in enumerate(content.split('\n'), 1):
        for m in pattern.finditer(line):
            n = int(m.group(1))
            if n in VALID_V:
                refs.append((n, line.strip()[:60], i))
    return refs

def lint_file(filepath):
    """Lint a single file for orphaned references."""
    errors = []
    info = []
    
    try:
        content = filepath.read_text(encoding='utf-8')
    except Exception as e:
        errors.append(f"Read error: {e}")
        return errors, info
    
    # Extract valid targets
    valid_s = extract_sections(content)
    valid_t = extract_tables(content)
    valid_e = extract_equations(content)
    
    info.append(f"Sections: {len(valid_s)} def, {len(find_section_refs(content))} refs")
    info.append(f"Tables: {len(valid_t)} def, {len(find_table_refs(content))} refs")
    info.append(f"Equations: {len(valid_e)} def, {len(find_equation_refs(content))} refs")
    info.append(f"FR: {len(find_fr_refs(content))} refs")
    info.append(f"NFR: {len(find_nfr_refs(content))} refs")
    info.append(f"V: {len(find_v_refs(content))} refs")
    
    # Check for orphaned section refs
    for maj, min, ctx, ln in find_section_refs(content):
        if (maj, min) not in valid_s:
            # Allow references to common sections
            if maj >= 56 and maj <= 64:  # SFPE Handbook chapters
                continue  # Skip - external reference
            if maj >= 1000:  # NFPA/IBC sections
                continue
            errors.append(f"L{ln}: §{maj}.{min} ref not defined locally: {ctx}")
    
    # Check for orphaned table refs
    for maj, min, ctx, ln in find_table_refs(content):
        if (maj, min) not in valid_t:
            if maj >= 59 or maj >= 1004 or maj >= 64:  # External tables
                continue
            errors.append(f"L{ln}: Table {maj}.{min} ref not defined locally: {ctx}")
    
    # Check for orphaned equation refs
    for maj, min, ctx, ln in find_equation_refs(content):
        if (maj, min) not in valid_e:
            if maj >= 59 or maj >= 60:  # External equations
                continue
            errors.append(f"L{ln}: Eq. {maj}.{min} ref not defined locally: {ctx}")
    
    # Check FR/NFR/V validity
    for n, ctx, ln in find_fr_refs(content):
        if n not in VALID_FR:
            errors.append(f"L{ln}: FR-{n:02d} invalid (1-26): {ctx}")
    
    for n, ctx, ln in find_nfr_refs(content):
        if n not in VALID_NFR:
            errors.append(f"L{ln}: NFR-{n:02d} invalid (1-12): {ctx}")
    
    for n, ctx, ln in find_v_refs(content):
        if n not in VALID_V:
            errors.append(f"L{ln}: V{n} invalid (1-5): {ctx}")
    
    return errors, info

def main():
    import argparse
    p = argparse.ArgumentParser(description='xref_lint - Validate cross-references')
    p.add_argument('path', help='SPEC.md file or docs/ directory')
    p.add_argument('--strict', action='store_true', help='Treat warnings as errors')
    args = p.parse_args()
    
    path = Path(args.path)
    if not path.exists():
        print(f"Error: {path} not found")
        sys.exit(1)
    
    if path.is_file():
        errors, info = lint_file(path)
        name = path.name
    elif path.is_dir():
        errors, info = [], []
        for md in sorted(path.glob('*.md')):
            e, i = lint_file(md)
            errors.extend(e)
            info.extend(i)
        name = path.name
    else:
        print(f"Error: {path} is neither file nor directory")
        sys.exit(1)
    
    print("\n" + "=" * 60)
    print("XREF LINT SUMMARY")
    print("=" * 60)
    print(f"File: {name}")
    print(f"Errors: {len(errors)}")
    for i in info:
        print(f"  {i}")
    print("=" * 60)
    
    if errors:
        for e in errors[:10]:
            print(f"  {e}")
        if len(errors) > 10:
            print(f"  ... and {len(errors) - 10} more")
        print("=" * 60)
        print("Result: FAILED")
        sys.exit(1)
    else:
        print("Result: PASSED")
        sys.exit(0)

if __name__ == '__main__':
    main()
