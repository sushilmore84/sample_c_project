# Emergency Premium Rule - Scattered Across 4 Files

## Visual Flow Diagram

```
CLAIM ARRIVES: Emergency Appendectomy
┌────────────────────────────────────────┐
│ Claim ID: 10001                        │
│ Patient: 5001                          │
│ Provider: 1001 (Dr. Smith)             │
│ Procedure: 44950 (Appendectomy)        │
│ Facility: FACILITY_ER                  │
│ Billed: $12,000                        │
└────────────┬───────────────────────────┘
             │
             ▼
┌────────────────────────────────────────────────────────┐
│  FILE 1: claim_validation.c                            │
│  Function: validate_emergency_facility()               │
│                                                        │
│  IF (claim->facility_type == FACILITY_ER)              │
│    claim->flags |= FLAG_EMERGENCY  ◄────── FRAGMENT 1 │
│                                                        │
│  Result: FLAG_EMERGENCY is SET                         │
└────────────┬───────────────────────────────────────────┘
             │
             ▼
┌────────────────────────────────────────────────────────┐
│  FILE 1: claim_validation.c                            │
│  Function: verify_emergency_procedure()                │
│                                                        │
│  IF (is_emergency_procedure(claim->procedure_code))    │
│    return 1  ◄──────────────────────── FRAGMENT 2    │
│                                                        │
│  ├─ Calls: is_emergency_procedure("44950")             │
│  │         (in reference_data.c)                       │
│  │                                                     │
│  └─ Searches: emergency_procedures[] table             │
│     ├─ "99281" ✗                                       │
│     ├─ "99282" ✗                                       │
│     ├─ "44950" ✓ FOUND!                                │
│                                                        │
│  Result: Emergency procedure VERIFIED                  │
└────────────┬───────────────────────────────────────────┘
             │
             ▼
┌────────────────────────────────────────────────────────┐
│  FILE 2: network_verification.c                        │
│  Function: verify_network_status()                     │
│                                                        │
│  provider = get_provider(claim->provider_id)           │
│                                                        │
│  ├─ Searches: network_providers[] array                │
│  │   ├─ provider_id: 1001                              │
│  │   ├─ name: "Dr. Smith"                              │
│  │   └─ network_status: NETWORK_IN  ◄── FRAGMENT 3   │
│                                                        │
│  Result: Provider is IN-NETWORK                        │
└────────────┬───────────────────────────────────────────┘
             │
             ▼
┌────────────────────────────────────────────────────────┐
│  FILE 3: cos_calculation.c                             │
│  Function: apply_emergency_premium()                   │
│                                                        │
│  // Check condition 1 (from Fragment 1)                │
│  IF (!(claim->flags & FLAG_EMERGENCY))                 │
│    return base_cos  // Not emergency                   │
│                                                        │
│  // Check condition 2 (from Fragment 3)                │
│  IF (!is_provider_in_network(provider))                │
│    return base_cos  // Not in-network                  │
│                                                        │
│  // ALL CONDITIONS MET - APPLY THE RULE!               │
│  premium_cos = base_cos * 1.5  ◄───────── FRAGMENT 4  │
│                                                        │
│  Input:  base_cos = $8,000                             │
│  Output: premium_cos = $12,000                         │
│                                                        │
│  Result: 50% PREMIUM APPLIED                           │
└────────────┬───────────────────────────────────────────┘
             │
             ▼
        FINAL COS: $12,000
```

## Data Dependencies

```
Fragment 1 (claim_validation.c)
    │
    │ Sets: claim->flags |= FLAG_EMERGENCY
    │
    ▼
Fragment 4 (cos_calculation.c)
    │
    │ Checks: claim->flags & FLAG_EMERGENCY
    │
    
Fragment 3 (network_verification.c)
    │
    │ Provides: provider->network_status
    │
    ▼
Fragment 4 (cos_calculation.c)
    │
    │ Uses: is_provider_in_network(provider)
    │

Fragment 2 (claim_validation.c)
    │
    │ Validates procedure is emergency
    │
    ▼
Fragment 4 (cos_calculation.c)
    │
    │ Assumes procedure already validated
    │
```

## Complete Rule Extraction

### What Traditional Tools See:

```
AST:
- Function: validate_emergency_facility
  - Sets flag 0x0001
  - Condition: field == 3

- Function: apply_emergency_premium
  - Checks flag 0x0001
  - Calculation: multiply by 1.5
  
Call Graph:
- validate_emergency_facility does not call apply_emergency_premium
- No direct connection visible

Data Flow:
- claim->flags written in one place
- claim->flags read in another place
```

### What LLM Understands:

```yaml
Business Rule: Emergency Procedure Premium

Complete Description:
  "For emergency procedures performed at Emergency Room facilities 
   by in-network providers, increase the standard reimbursement 
   rate by 50%."

Why It Exists:
  "Emergency care requires 24/7 availability, specialized resources, 
   and immediate response capabilities. The premium compensates 
   providers for maintaining these emergency care capabilities."

Conditions (ALL must be true):
  1. Facility Type: Emergency Room (FACILITY_ER = 3)
  2. Procedure Code: Must be in approved emergency procedures list
  3. Provider Status: Must be in-network and active

Action:
  Base COS × 1.5 = Final COS

Example:
  Base Rate: $8,000
  After Premium: $12,000
  Benefit: $4,000 additional payment

Code Locations:
  claim_validation.c:32-38    (Emergency facility detection)
  claim_validation.c:48-55    (Emergency procedure verification)
  reference_data.c:15-25      (Emergency procedures table)
  network_verification.c:25-42 (Network status determination)
  cos_calculation.c:45-68     (Premium application)

Dependencies:
  - emergency_procedures[] table (17 procedures, in-memory)
  - network_providers[] array (provider network status)
  - FLAG_EMERGENCY (0x0001) - shared state flag
  - procedure_rates[] table (binary search for base rates)

Execution Flow:
  Step 1: Claim enters system
  Step 2: Edit process validates facility → Sets FLAG_EMERGENCY
  Step 3: Edit process validates procedure → Confirms emergency type
  Step 4: Network verification determines provider status
  Step 5: COS calculation checks all conditions
  Step 6: If all true → Apply 1.5x multiplier
  
Statistics:
  - Applies to ~15% of all claims
  - Average base cost: $8,000
  - Average premium: $4,000
  - Total additional costs: $4,000 per claim
```

## Why This Is Hard for Traditional Tools

1. **No Direct Call Chain**: validate_emergency_facility() doesn't call apply_emergency_premium()
2. **Shared State**: They communicate via claim->flags
3. **Multiple Files**: Spans 4 different source files
4. **Conditional Logic**: Both functions have conditions that must align
5. **Reference Data**: Depends on in-memory lookup tables
6. **Business Context**: Technical code doesn't explain WHY

## Why LLM Helps

1. ✓ **Understands Intent**: "This is an emergency premium rule"
2. ✓ **Connects Fragments**: "These 4 functions implement one rule"
3. ✓ **Explains Business Logic**: "Compensates for 24/7 availability"
4. ✓ **Provides Context**: "15% of claims, $4,000 average premium"
5. ✓ **Natural Language**: Business analysts can understand it

## The Challenge

**Your Task**: Build a system that can automatically:
1. Identify these 4 fragments belong together
2. Trace the FLAG_EMERGENCY through the code
3. Understand the complete business rule
4. Generate the documentation above

**Approach**:
- Traditional AST/Graphs: Find the fragments and connections
- LLM: Understand what they mean together
- Combine: Complete, accurate, readable documentation

---

This is EXACTLY what your manager described:
> "Most business rules in system code are not local.
>  They are spread across functions and depend on flags, 
>  return codes, and shared state."

Now you can see it in action! 🎯
