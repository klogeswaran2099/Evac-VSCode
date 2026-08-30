#!/usr/bin/env python3
# =============================================================================
# EVAC-SIM: FR-24 Hardcoded Physics Constants Linter
# =============================================================================
#
# This script checks C++ source files for hardcoded physics constants.
# FR-24: Zero hardcoded physics constants in C++ - all constants must come
# from params.hpp.
#
# The linter distinguishes between:
#   - Bad: Default parameter values for physics
#   - OK: Zero initialization, clamping values, mathematical constants
#
# Usage:
#   python fr24_lint.py src/
#   python fr24_lint.py src/ --strict
#
# Exit codes:
#   0: No hardcoded constants found
#   1: Hardcoded constants found
#   2: Error
#
# =============================================================================

import re
import sys
import os
from pathlib import Path
from typing import List, Tuple, Set

# Physics-related default parameter patterns (BAD - should come from params)
# These are defaults in struct/class definitions or function parameters
BAD_PATTERNS = [
    # Walking speeds as defaults
    (r'float32\s+\w+\s*=\s*1\.2f\b', 'DEFAULT_SPEED', 'Default walking speed'),
    (r'float32\s+\w+\s*=\s*0\.9f\b', 'DEFAULT_SPEED', 'Default child speed'),
    (r'float32\s+\w+\s*=\s*0\.8f\b', 'DEFAULT_SPEED', 'Default elderly speed'),
    (r'float32\s+\w+\s*=\s*0\.6f\b', 'DEFAULT_SPEED', 'Default wheelchair speed'),
    (r'float32\s+\w+\s*=\s*2\.0f\b', 'DEFAULT_SPEED', 'Default max speed'),

    # Density defaults
    (r'float32\s+\w+\s*=\s*3\.8f\b', 'DEFAULT_DENSITY', 'Default max density'),
    (r'float32\s+\w+\s*=\s*5\.4f\b', 'DEFAULT_DENSITY', 'Default packing density'),

    # Flow rate defaults
    (r'float32\s+\w+\s*=\s*0\.91f\b', 'DEFAULT_FLOW', 'Default specific flow'),
    (r'float32\s+\w+\s*=\s*0\.65f\b', 'DEFAULT_FLOW', 'Default stair flow'),

    # Geometric defaults (not including math operations)
    (r'float32\s+\w+\s*=\s*0\.9f\b.*width', 'DEFAULT_WIDTH', 'Default door width'),
    (r'float32\s+\w+\s*=\s*1\.0f\b.*width', 'DEFAULT_WIDTH', 'Default width'),
    (r'float32\s+\w+\s*=\s*0\.15f\b', 'DEFAULT_BL', 'Default boundary layer'),
    (r'float32\s+\w+\s*=\s*0\.3f\b.*radius', 'DEFAULT_RADIUS', 'Default agent radius'),
    (r'float32\s+\w+\s*=\s*0\.5f\b.*slope', 'DEFAULT_SLOPE', 'Default stair slope'),
]

# Patterns that indicate the line is safe (not physics defaults)
SAFE_INDICATORS = [
    r'// \[P\d]\]',           # Provenance tag comment
    r'assert\s*\(',           # Assertion
    r'throw\s+',             # Exception
    r'std::numeric_limits',   # Numeric limits
    r'#define',               # Preprocessor
    r'return\s+',            # Return statement
    r'>\s*0\.',              # Greater than comparison
    r'<\s*0\.',              # Less than comparison
    r'>=\s*0\.',             # Greater or equal
    r'<=\s*0\.',             # Less or equal
    r'==\s*0\.',             # Equality comparison
    r'!=\s*0\.',             # Not equal comparison
    r'std::max\s*\(',        # std::max
    r'std::min\s*\(',        # std::min
    r'std::clamp\s*\(',      # std::clamp
    r'std::abs\s*\(',        # std::abs
    r'sqrtf?\s*\(',          # sqrt function
    r'exp\s*\(',             # exp function
    r'log\s*\(',             # log function
    r'cos\s*\(',             # cos function
    r'sin\s*\(',             # sin function
    r'tan\s*\(',             # tan function
    r'pow\s*\(',             # pow function
    r'length_squared\s*\(',   # Vector operation
    r'dot\s*\(',             # Vector operation
    r'cross\s*\(',           # Vector operation
    r'normalized\s*\(',      # Vector operation
    r'distance_to\s*\(',     # Distance function
    r'centroid\s*\(',        # Centroid calculation
    r'area\s*\(',            # Area calculation
    r'perimeter\s*\(',       # Perimeter calculation
    r'if\s*\(',              # If statement
    r'for\s*\(',             # For loop
    r'while\s*\(',           # While loop
    r'operator',             # Operator overloading
    r'epsilon',              # Epsilon constant
]

# Directories to skip
SKIP_DIRS = {'build', 'deps', 'dependencies', 'external', 'third_party', '.git'}

# File extensions to check
CHECK_EXTENSIONS = {'.cpp', '.hpp', '.h', '.cc'}


class PhysicsLint:
    def __init__(self):
        self.errors: List[Tuple[str, int, str, str, str]] = []
        self.warnings: List[Tuple[str, int, str, str, str]] = []

    def add_error(self, file: str, line: int, line_content: str, pattern: str, description: str):
        self.errors.append((file, line, line_content.strip(), pattern, description))

    def has_errors(self) -> bool:
        return len(self.errors) > 0

    def print_report(self):
        print("=" * 70)
        print("FR-24 Hardcoded Physics Constants Linter")
        print("=" * 70)
        print()

        if self.errors:
            print(f"ERRORS: {len(self.errors)}")
            print("-" * 70)
            for file, line, content, pattern, desc in self.errors:
                print(f"  {file}:{line}")
                print(f"    Type: {pattern}")
                print(f"    {desc}")
                print(f"    Line: {content[:70]}")
                print()

        print("=" * 70)
        print(f"Total errors: {len(self.errors)}")
        print("=" * 70)


def should_skip(path: Path) -> bool:
    """Check if path should be skipped."""
    parts = set(path.parts)
    return bool(parts & SKIP_DIRS)


def is_safe_line(line: str) -> bool:
    """Check if line is safe (doesn't need physics constants from params)."""
    # Skip preprocessor
    if line.strip().startswith('#'):
        return True

    # Skip comments
    if '//' in line:
        # Check for provenance tags
        if '[P1]' in line or '[P2]' in line or '[P3]' in line:
            return True
        line = line.split('//')[0]
        if not line.strip():
            return True

    # Check for safe indicators
    for pattern in SAFE_INDICATORS:
        if re.search(pattern, line):
            return True

    return False


def check_file(file_path: Path, checker: PhysicsLint):
    """Check a single file for hardcoded physics constants."""
    try:
        with open(file_path, 'r', encoding='utf-8') as f:
            lines = f.readlines()
    except Exception as e:
        print(f"Error reading {file_path}: {e}", file=sys.stderr)
        return

    file_str = str(file_path)

    for line_num, line in enumerate(lines, 1):
        stripped = line.strip()
        if not stripped:
            continue

        # Skip safe lines
        if is_safe_line(line):
            continue

        # Check for bad patterns
        for pattern, pattern_name, description in BAD_PATTERNS:
            if re.search(pattern, line, re.IGNORECASE):
                # Double-check it's not from params
                if 'params::' not in line and 'Params::' not in line:
                    checker.add_error(file_str, line_num, line, pattern_name, description)


def check_directory(dir_path: Path, checker: PhysicsLint):
    """Recursively check directory for C++ files."""
    for root, dirs, files in os.walk(dir_path):
        # Skip certain directories
        dirs[:] = [d for d in dirs if d not in SKIP_DIRS]

        for file in files:
            if any(file.endswith(ext) for ext in CHECK_EXTENSIONS):
                file_path = Path(root) / file
                if not should_skip(file_path):
                    check_file(file_path, checker)


def main():
    import argparse

    parser = argparse.ArgumentParser(description='FR-24 Hardcoded Physics Constants Linter')
    parser.add_argument('path', nargs='?', default='.', help='Path to check')
    parser.add_argument('--strict', action='store_true', help='Treat warnings as errors')

    args = parser.parse_args()

    checker = PhysicsLint()
    path = Path(args.path)

    if not path.exists():
        print(f"Error: {path} does not exist", file=sys.stderr)
        return 2

    if path.is_file():
        check_file(path, checker)
    elif path.is_dir():
        check_directory(path, checker)
    else:
        print(f"Error: {path} is not a file or directory", file=sys.stderr)
        return 2

    checker.print_report()
    return 1 if checker.has_errors() else 0


if __name__ == '__main__':
    sys.exit(main())
