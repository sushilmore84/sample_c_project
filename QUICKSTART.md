# Quick Start Guide: Testing Your Analysis Approach

## What You Have

A realistic C codebase simulating a healthcare claims processing system with scattered business logic - exactly like what your manager described.

## Quick Test (5 minutes)

```bash
# 1. Compile and run
cd /home/claude/claims_system
make run

# 2. Look at the output
# You'll see business rules being applied:
# - "[RULE APPLIED] Emergency Premium"
# - "[RULE APPLIED] Out-of-Network Penalty"
# - "[RULE APPLIED] High Value Flag Set"
```

## Key Business Rule to Trace

**Emergency Procedure Premium Rule** - This is the PERFECT test case because it's scattered across 4 files!

### Manual Trace Exercise

Try to manually trace this rule through the code:

1. **Start**: Claim 10001 - Appendectomy at Emergency Room
2. **Question**: How does the system decide to apply the 1.5x premium?
3. **Trace it**:
   - Find where `FLAG_EMERGENCY` is set
   - Find where it's checked
   - Find where the 1.5x multiplier is applied
   - Find the network status check

### Files to Look At

```
claim_validation.c
├─ validate_emergency_facility() → Sets FLAG_EMERGENCY
└─ verify_emergency_procedure() → Checks procedure table

network_verification.c
└─ is_provider_in_network() → Returns network status

cos_calculation.c
└─ apply_emergency_premium() → THE ACTUAL RULE!
```

## Testing Your Tools

### Test 1: Build AST

Use Clang to parse the files:

```python
import clang.cindex as clang

index = clang.Index.create()
tu = index.parse('claim_validation.c')

# Find the validate_emergency_facility function
for node in tu.cursor.walk_preorder():
    if node.kind == clang.CursorKind.FUNCTION_DECL:
        if 'emergency' in node.spelling.lower():
            print(f"Found: {node.spelling}")
```

### Test 2: Build Call Graph

Find all functions that touch the `claim_t` structure:

```python
# Parse all files
# Find functions with claim_t parameter
# Build relationships
```

### Test 3: Build Data Flow Graph

Trace the `FLAG_EMERGENCY` flag:
- Where is it set? (claim_validation.c)
- Where is it checked? (cos_calculation.c)
- What happens when it's set?

### Test 4: Use LLM

Feed the 4 related functions to Claude and ask:

```
Prompt: "These 4 functions work together to implement a business rule.
Analyze them and explain what business rule they implement."

Functions:
1. validate_emergency_facility() from claim_validation.c
2. verify_emergency_procedure() from claim_validation.c
3. is_provider_in_network() from network_verification.c
4. apply_emergency_premium() from cos_calculation.c
```

Expected LLM output: Should identify the complete Emergency Premium rule!

## Expected Results

### All Business Rules in This System

Your tool should extract at least these rules:

1. **Emergency Procedure Premium**
   - Scattered across 4 files
   - 50% premium for emergency care at ER by in-network providers

2. **Out-of-Network Penalty**
   - Scattered across 2 files
   - 30% reduction for out-of-network providers

3. **High-Value Claim Flagging**
   - Scattered across 2 files
   - Flag claims > $10,000 for review

4. **Date of Service Validation**
   - Localized in 1 function
   - Must be within 365 days, not in future

5. **Procedure Code Validation**
   - Uses binary search
   - Checks against procedure_rates table

6. **Duplicate Claim Detection**
   - In audit module
   - Checks history for same patient/proc/date

7. **Fraud Risk Assessment**
   - In audit module
   - Multiple risk factors evaluated

## Validation

Run the system and check output against your extracted rules:

```bash
./claims_system | grep "RULE APPLIED"
```

You should see:
- Emergency Premium applied to Claims 10001 and 10004
- Out-of-Network Penalty applied to Claim 10003
- High Value Flag set for Claims 10001 and 10004

## Sample Extraction Output

Your tool should produce something like:

```yaml
rule_id: EMERGENCY_PREMIUM_001
rule_name: Emergency Procedure Premium
description: >
  Emergency procedures at ER facilities receive 50% premium 
  when performed by in-network providers
conditions:
  - facility_type == FACILITY_ER
  - procedure_code IN emergency_procedures_table
  - provider network_status == NETWORK_IN
action:
  - cos = base_rate × 1.5
code_locations:
  - claim_validation.c:32 (FLAG_EMERGENCY set)
  - claim_validation.c:48 (procedure verification)
  - network_verification.c:25 (network check)
  - cos_calculation.c:45 (premium application)
dependencies:
  - emergency_procedures table
  - network_providers list
  - FLAG_EMERGENCY flag
execution_flow:
  1. Validate facility is ER → Set FLAG_EMERGENCY
  2. Verify procedure in emergency list → Continue
  3. Check provider network status → Get status
  4. If all TRUE → Apply 1.5x multiplier
business_rationale: >
  Compensates providers for 24/7 emergency care capabilities
```

## Makefile Analysis Test

Your manager mentioned the Makefile. Test extracting build info:

```python
# Read Makefile
with open('Makefile') as f:
    content = f.read()

# Extract:
# - CFLAGS = -std=c99 -Wall -Wextra -g -I.
# - This tells you: C99 standard, include path is current directory
# - You'll need this for Clang parser configuration
```

## Next Steps

1. ✅ Understand the codebase (read README.md)
2. ✅ Run the system (make run)
3. ✅ Manually trace one rule (Emergency Premium)
4. ⏳ Build AST parser for all files
5. ⏳ Build call graph
6. ⏳ Build data flow graph for flags
7. ⏳ Use LLM to understand rule fragments
8. ⏳ Generate documentation

## Success Criteria

Your approach works if you can:

✓ Automatically identify the 4 files involved in Emergency Premium rule
✓ Trace the FLAG_EMERGENCY through the code
✓ Generate human-readable description of the rule
✓ Show the execution flow
✓ Identify all 7+ business rules in the system

## Common Pitfalls to Avoid

❌ Only analyzing individual functions (rules span multiple functions!)
❌ Ignoring flags (they're critical for inter-function communication!)
❌ Not handling binary search lookups (business rules depend on tables)
❌ Missing the independent modules (Edit vs Audit)
❌ Not tracking data flow (need to see how data moves through system)

## Tips

💡 Start with the Emergency Premium rule - it's the best example
💡 Use the output messages ("[RULE APPLIED]") to validate your extraction
💡 The README.md has detailed explanations of each rule
💡 Compare your extracted rules against the expected rules list

## Questions to Answer

Your analysis should be able to answer:

1. "How many business rules are in this system?" → ~7-8
2. "What is the Emergency Premium rule?" → 1.5x for ER + emergency proc + in-network
3. "Which files implement the Emergency Premium?" → 4 files
4. "What flags are used?" → 5 flags total
5. "How does Edit module differ from Audit?" → Independent, different rules
6. "What in-memory tables exist?" → 3 main tables
7. "What's the complete workflow for processing a claim?" → Load→Edit→Audit→Release

Good luck! This is exactly the type of codebase you'll encounter in production.
