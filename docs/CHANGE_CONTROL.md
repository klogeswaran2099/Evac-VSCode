# EVAC-SIM Parameter Change Control Process

**Version:** 1.0 | **Status:** Active | **Phase 0 Requirement**

---

## Purpose

This document defines the change control process for EVAC-SIM parameters, as required by SPEC.md v1.2 §15 (Parameter Governance) and Appendix D.

---

## Change Control Process

All safety-relevant parameter changes require the following process:

### 5-Step Process

```
1. PROPOSE  → 2. EVIDENCE  → 3. ANALYSIS  → 4. REGRESSION  → 5. REVIEW  → 6. PROMOTE
```

---

## Step 1: PROPOSE

**Who:** Any contributor

**Requirements:**
- Written proposal documenting:
  - Parameter name and current value
  - Proposed new value
  - Rationale for change
  - Affected functionality

**Output:** Change proposal document

---

## Step 2: EVIDENCE

**Who:** Author of proposal

**Requirements:**
- Verbatim primary-source quote (archived in `docs/sources/`)
- Secondary sources cited
- Justification for direction of conservatism

**Output:** Sourced evidence document

---

## Step 3: ANALYSIS

**Who:** Technical reviewer

**Requirements:**
- Direction-of-conservatism audit
- Impact assessment on all affected functionality
- Safety factor analysis
- Backup calculations

**Output:** Analysis report

---

## Step 4: REGRESSION

**Who:** Author

**Requirements:**
- Update all affected test files
- Golden vector recalculation if needed
- Property-based test updates
- RiMEA test validation

**Output:** Updated tests, regression report

---

## Step 5: REVIEW

**Who:** Second reviewer (fresh-session AI for solo project)

**Requirements:**
- Independent verification of evidence
- Review of analysis and regression
- Transcript archived in `docs/reviews/`

**Output:** Review transcript, approval/rejection

---

## Step 6: PROMOTE

**Who:** Project maintainer

**Requirements:**
- All previous steps complete
- Clean CI
- Commit with reference to this document

**Output:** Approved change committed

---

## Provenance Tag Rules

### [P1] - Primary Source in Hand
- Requires verbatim citation
- Page/equation/table reference
- No additional approval needed beyond regression

### [P2] - Secondary Sources Pending Primary
- Requires evidence of ≥2 consistent sources
- Primary extraction plan documented
- Deadline for P1 extraction: Phase 2 for NFPA/IBC, Phase 3 for ORCA/contact/impatience

### [P3] - Engineering Judgment
- Requires documented justification
- Barred from compliance-labeled output
- Must be clearly flagged in UI

### [P2-Pending] - Extraction Required
- Must complete extraction before compliance use
- Deadline enforced by CI

---

## Compliance Labeled Output

Safety-critical output must:
1. Exclude all [P3] parameters
2. Exclude [P2] parameters without primary verification
3. Include provenance census in report
4. Flag any extrapolated values
5. Document withdrawn-datasets acknowledgment (Pauls, Fruin)

---

## Template: Change Proposal

```markdown
# Parameter Change Proposal: [Parameter Name]

## Current Value
[Value] [Units]

## Proposed Value
[Value] [Units]

## Rationale
[2-3 sentences]

## Evidence
[Primary source quote]
[Secondary sources]

## Impact Assessment
[Affected functionality]
[Direction of conservatism]

## Tests to Update
- [Test file]: [Change required]
```

---

## Change Log

| Date | Parameter | Change | Justification | Reviewer |
|------|-----------|--------|---------------|-----------|
| TBD | TBD | TBD | TBD | TBD |

---

## References

- SPEC.md v1.2 §15 (Parameter Governance)
- Appendix D (Change Control)
- §2.3 (Provenance Schema)
- SFPE Handbook 5th Ed. Ch. 64 (Movement through Fire)
