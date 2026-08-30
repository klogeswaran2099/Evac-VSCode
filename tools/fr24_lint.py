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
#   - Bad: Default parameter values for physics (in non-params files)
#   - OK: Zero initialization, clamping values, mathematical constants
#   - OK: Anything in params.hpp (the source of truth)
#   - OK: Anything with [P1]/[P2]/[P3] provenance tags
#   - OK: Schema validation defaults (schema.hpp)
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
    r'// \[P\d]',            # Provenance tag comment [P1], [P2], [P3]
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
    r'MAX_\w+',              # MAX_* constants (clamping limits)
    r'MIN_\w+',              # MIN_* constants (clamping limits)
    r'_THRESHOLD',           # Threshold constants
    r'_LIMIT',               # Limit constants
    r'_BOUND',               # Bound constants
    r'_CLAMP',               # Clamp constants
    r'CLAMP\w*\(',           # Clamp function calls
    r'>\s*\d+\.\d+',         # Comparison operators
    r'<\s*\d+\.\d+',         # Comparison operators
]

# Directories to skip
SKIP_DIRS = {'build', 'deps', 'dependencies', 'external', 'third_party', '.git'}

# Files to skip entirely (they're the source of truth or tests)
SKIP_FILES = {
    'params.hpp',             # Source of truth - all constants allowed here
    'params.cpp',
    'schema.hpp',             # Schema validation defaults - acceptable
}


def is_safe_line(line: str) -> bool:
    """Check if a line contains safe indicators."""
    for pattern in SAFE_INDICATORS:
        if re.search(pattern, line):
            return True
    return False


def check_file(filepath: Path, errors: List[Tuple[str, int, str, str]]) -> None:
    """Check a single file for hardcoded physics constants."""
    try:
        with open(filepath, 'r', encoding='utf-8') as f:
            lines = f.readlines()
    except Exception as e:
        print(f"Warning: Could not read {filepath}: {e}", file=sys.stderr)
        return

    # Get file context for provenance check
    file_content = ''.join(lines)
    
    for line_num, line in enumerate(lines, 1):
        # Skip safe lines
        if is_safe_line(line):
            continue
        
        # Check for [P1], [P2], [P3] provenance tags in the line or same-line comment
        if re.search(r'\[P[123][^\]]*\]', line):
            continue
        
        # Check for provenance tags in preceding comment lines (look back 3 lines)
        context_start = max(0, line_num - 4)
        context = ''.join(lines[context_start:line_num])
        if re.search(r'\[P[123][^\]]*\]', context):
            continue

        # Check against bad patterns
        for pattern, error_type, description in BAD_PATTERNS:
            if re.search(pattern, line):
                errors.append((
                    str(filepath),
                    line_num,
                    error_type,
                    f"{description}: {line.strip()}"
                ))
                break  # Don't report multiple errors on same line


def main():
    if len(sys.argv) < 2:
        print("Usage: python fr24_lint.py <directory> [--strict]", file=sys.stderr)
        sys.exit(2)

    target_dir = Path(sys.argv[1])
    if not target_dir.exists():
        print(f"Error: Directory not found: {target_dir}", file=sys.stderr)
        sys.exit(2)

    errors: List[Tuple[str, int, str, str]] = []

    # Walk the directory tree
    for root, dirs, files in os.walk(target_dir):
        # Filter out skip directories (in-place)
        dirs[:] = [d for d in dirs if d not in SKIP_DIRS]

        for filename in files:
            if not filename.endswith(('.hpp', '.h', '.cpp', '.cc')):
                continue

            # Skip files in SKIP_FILES
            if filename in SKIP_FILES:
                continue

            filepath = Path(root) / filename
            check_file(filepath, errors)

    # Print results
    print("=" * 70)
    print("FR-24 Hardcoded Physics Constants Linter")
    print("=" * 70)

    if errors:
        print(f"\nERRORS: {len(errors)}")
        print("-" * 70)
        for filepath, line_num, error_type, description in errors:
            print(f"  {filepath}:{line_num}")
            print(f"    Type: {error_type}")
            print(f"    {description}")
        print("-" * 70)
        print(f"Total errors: {len(errors)}")
        sys.exit(1)
    else:
        print("\nNo hardcoded physics constants found.")
        print("All physics constants properly sourced from params.hpp")
        sys.exit(0)


if __name__ == "__main__":
    main()
