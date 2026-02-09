# Claims Processing System - Sample Codebase

## Overview

This is a realistic simulation of a legacy C codebase for healthcare claims processing. It demonstrates the key challenges your manager mentioned:

1. **Scattered Business Logic** - Rules span multiple files and functions
2. **Shared State** - Flags and return codes communicate between modules
3. **Independent Modules** - Edit and Audit operate separately
4. **In-Memory Lookups** - Binary search in reference tables
5. **Complex Dependencies** - Understanding one rule requires tracing across files

## System Architecture

```
┌─────────────────────────────────────────────────────────┐
│                   Claims Processing System               │
└─────────────────────────────────────────────────────────┘

         ┌──────────────┐
         │  Reference   │
         │    Data      │ ← Loaded at startup (binary search tables)
         └──────┬───────┘
                │
    ┌───────────┴──────────────────────────────┐
    │                                           │
    ▼                                           ▼
┌─────────┐                               ┌─────────┐
│  EDIT   │                               │  AUDIT  │
│ Module  │                               │ Module  │
│         │                               │         │
│ - Validate                              │ - Duplicate Check
│ - Set Flags                             │ - Fraud Detection
└────┬────┘                               └────┬────┘
     │                                         │
     └────────────┬────────────────────────────┘
                  │
                  ▼
           ┌─────────────┐
           │    COS      │
           │ Calculation │ ← Business rules come together here
           └─────────────┘
```

## Files Structure

### Core Data Structures
- **claim.h** - Defines claim, patient, provider structures and constants

### Reference Data (In-Memory Lookups)
- **reference_data.c** - Emergency procedures table, rates table, provider network
  - Uses `bsearch()` for fast lookups (binary search)
  - Loaded at startup

### Processing Modules
- **claim_validation.c** - EDIT Module
  - Validates dates, procedures, facility types
  - **Sets FLAG_EMERGENCY** (fragment of business rule)
  
- **network_verification.c** - Network Status Module
  - Verifies provider is in/out of network
  - **Provides network status** (fragment of business rule)
  
- **cos_calculation.c** - COS Calculation Module
  - **Applies emergency premium** (fragment of business rule)
  - **Applies network adjustments** (fragment of business rule)
  - Where distributed rules come together!
  
- **audit.c** - AUDIT Module (Independent)
  - Duplicate detection
  - Fraud risk assessment
  - Medical necessity review

### Main Program
- **main.c** - Orchestrates LOAD, EDIT, AUDIT, RELEASE processes

### Build System
- **Makefile** - Traditional Makefile (no CMake, as your manager mentioned)

## Key Business Rules to Extract

### Rule 1: Emergency Procedure Premium (SCATTERED ACROSS 4 FILES!)

**Complete Rule:**
> "For emergency procedures performed at Emergency Room facilities by in-network providers, where the procedure is on the approved emergency procedures list, increase the standard reimbursement rate by 50%."

**Code Locations:**
1. **claim_validation.c:validate_emergency_facility()** 
   - Sets FLAG_EMERGENCY if facility_type == FACILITY_ER
   
2. **claim_validation.c:verify_emergency_procedure()**
   - Checks procedure code against emergency_procedures table
   - Uses `is_emergency_procedure()` from reference_data.c
   
3. **network_verification.c:is_provider_in_network()**
   - Returns network status
   
4. **cos_calculation.c:apply_emergency_premium()**
   - **THE ACTUAL RULE**: If all conditions met, multiply by 1.5

**This demonstrates the exact challenge your manager described!**

### Rule 2: Out-of-Network Penalty

**Complete Rule:**
> "If a provider is out-of-network, reduce the reimbursement by 30%."

**Code Locations:**
1. **network_verification.c** - Determines network status
2. **cos_calculation.c:apply_network_adjustment()** - Applies 0.7 multiplier

### Rule 3: High-Value Claim Flagging

**Complete Rule:**
> "If COS exceeds $10,000, flag the claim for additional manual review."

**Code Locations:**
1. **reference_data.c** - Defines HIGH_VALUE_THRESHOLD constant
2. **cos_calculation.c:check_high_value_threshold()** - Sets FLAG_HIGH_VALUE

### Rule 4: Duplicate Claim Detection

**Complete Rule:**
> "If the same patient, procedure code, and date of service already exist in the system as a paid claim, reject as duplicate."

**Code Locations:**
1. **audit.c:check_duplicate_claim()** - Searches claim history

### Rule 5: Date of Service Validation

**Complete Rule:**
> "Service date must not be in the future and must be within 365 days of submission (timely filing rule)."

**Code Locations:**
1. **claim_validation.c:validate_date_of_service()** - Implements both checks

## Data Flow: Emergency Premium Example

This shows how the Emergency Premium rule flows through the system:

```
Step 1: Load Claim
  ├─ claim.facility_type = FACILITY_ER
  ├─ claim.procedure_code = "44950" (appendectomy)
  └─ claim.provider_id = 1001

Step 2: EDIT Process (claim_validation.c)
  ├─ validate_emergency_facility()
  │  └─ Checks: facility_type == FACILITY_ER? YES
  │     └─ Action: claim.flags |= FLAG_EMERGENCY
  │
  └─ verify_emergency_procedure()
     └─ Calls: is_emergency_procedure("44950")
        └─ Searches: emergency_procedures table
           └─ Result: FOUND → Return 1

Step 3: Get Provider Info (network_verification.c)
  └─ verify_network_status()
     └─ Calls: get_provider(1001)
        └─ Searches: network_providers array
           └─ Returns: provider with network_status = NETWORK_IN

Step 4: Calculate COS (cos_calculation.c)
  ├─ get_base_rate() → Returns $8,000
  │
  ├─ apply_emergency_premium()
  │  ├─ Check: claim.flags & FLAG_EMERGENCY? YES (from Step 2)
  │  ├─ Check: is_provider_in_network()? YES (from Step 3)
  │  └─ Action: base_cos = $8,000 * 1.5 = $12,000 ✓
  │
  └─ Final COS: $12,000
```

**Key Insight:** The complete business rule requires information from 4 different functions across 3 different files!

## Flags (Shared State)

Flags are how business rules communicate across modules:

```c
#define FLAG_EMERGENCY      0x0001  // Set by: claim_validation.c
                                    // Used by: cos_calculation.c

#define FLAG_HIGH_VALUE     0x0002  // Set by: cos_calculation.c
                                    // Used by: audit.c

#define FLAG_REQUIRES_AUTH  0x0004  // Set by: claim_validation.c
                                    // Used by: audit.c

#define FLAG_DUPLICATE      0x0008  // Set by: audit.c
                                    // Used by: reporting

#define FLAG_FRAUD_RISK     0x0010  // Set by: audit.c
                                    // Used by: manual review
```

## How to Build and Run

```bash
# Compile
make

# Run
./claims_system

# Or combine
make run

# Clean
make clean
```

## Expected Output

The system will process 4 sample claims and show:
1. Load process - Claims being loaded
2. Edit process - Validation with flag setting
3. Audit process - Duplicate detection, fraud checks
4. Release process - COS calculation with rule application
5. Summary - Final results

Look for lines starting with `[RULE APPLIED]` to see business rules in action.

## Using This for Your Analysis

### Challenge 1: Extract the Emergency Premium Rule

Try to use your tools to:
1. Identify all functions involved in the Emergency Premium rule
2. Trace the data flow from FLAG_EMERGENCY being set to being used
3. Build a call graph showing the relationships
4. Use LLM to synthesize the complete rule from the fragments

### Challenge 2: Find All Business Rules

How many distinct business rules can you extract from this codebase?

**Expected:** At least 7-8 business rules

### Challenge 3: Generate Documentation

Can your system automatically generate documentation like:
- "Emergency Procedure Premium Rule"
- Complete conditions
- Actions taken
- Code locations
- Business rationale

## Key Patterns to Look For

### Pattern 1: Flag Setting and Checking
```c
// File A: Set flag
c->flags |= FLAG_EMERGENCY;

// File B: Check flag
if (c->flags & FLAG_EMERGENCY) {
    // Business logic
}
```

### Pattern 2: Table Lookups (Binary Search)
```c
// Business rules depend on reference data
procedure_rate_t *rate = bsearch(...);
if (rate->is_emergency) {
    // Business logic
}
```

### Pattern 3: Conditional Chains
```c
// Multiple conditions = business rule
if (condition1 && condition2 && condition3) {
    // This is likely a business rule
}
```

### Pattern 4: Calculation Modifiers
```c
// Mathematical operations on business entities
base_cos = base_cos * 1.5;  // Premium
base_cos = base_cos * 0.7;  // Penalty
```

## Simulating Your Real System

This sample system demonstrates:

✓ **Scattered logic** - Rules span multiple files
✓ **Shared state** - Flags communicate between functions
✓ **Independent modules** - Edit and Audit don't call each other
✓ **In-memory lookups** - Binary search tables
✓ **Complex dependencies** - Need to trace across files
✓ **Makefile build** - No CMake/Bazel
✓ **C99 standard** - As your manager specified

## Next Steps

1. **Parse this codebase** with Clang
2. **Build AST and graphs** (CFG, DFG, Call Graph)
3. **Use LLM** to understand the Emergency Premium rule
4. **Extract** all business rules
5. **Generate documentation** for each rule
6. **Validate** by running the system and comparing

## Questions This System Answers

1. ✓ How are business rules scattered across files?
2. ✓ What do "flags" and "shared state" mean?
3. ✓ How do independent modules operate?
4. ✓ What are "B searches" (binary searches)?
5. ✓ Why is AST + Graph + LLM needed?

## Additional Test Cases You Can Add

Try adding claims with:
- Different facility types (to test rule variations)
- Very high amounts (to test high-value flagging)
- Out-of-network providers (to test penalty rule)
- Duplicate procedures (to test audit rules)
- Invalid dates (to test validation rules)

Modify the code in `main.c:load_claims_batch()` to add more test scenarios.

---

## For Your Manager

This codebase demonstrates exactly the challenges you described:
- ✓ Business rules NOT local
- ✓ Spread across functions
- ✓ Depend on flags, return codes, shared state
- ✓ Edit and Audit operate independently
- ✓ Binary searches in memory
- ✓ Traditional Makefile
- ✓ C99 standard

Perfect sandbox for developing your AST + Graph + LLM approach!
