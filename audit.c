#include "claim.h"
#include <string.h>
#include <stdio.h>

/*
 * AUDIT MODULE
 * 
 * This module operates INDEPENDENTLY from the Edit module.
 * It runs AFTER claims are validated and COS is calculated.
 * 
 * Business Rules:
 * 1. Duplicate Claim Detection
 * 2. Fraud Risk Assessment
 * 3. Medical Necessity Review (for high-value claims)
 */

/* Simulated claim history database */
static claim_t *claim_history[1000];
static int claim_history_count = 0;

/*
 * BUSINESS RULE: Duplicate Claim Detection
 * 
 * Rule: If same patient, same procedure, same date of service
 * already exists in system, flag as duplicate
 * 
 * Business Rationale: Prevents double-payment for same service
 */
int check_duplicate_claim(claim_t *c) {
    for (int i = 0; i < claim_history_count; i++) {
        claim_t *existing = claim_history[i];
        
        /* Check for duplicate */
        if (existing->patient_id == c->patient_id &&
            strcmp(existing->procedure_code, c->procedure_code) == 0 &&
            existing->date_of_service == c->date_of_service &&
            existing->status == STATUS_PAID) {
            
            /* DUPLICATE FOUND */
            c->flags |= FLAG_DUPLICATE;
            c->error_code = ERR_DUPLICATE;
            strcpy(c->error_message, "Duplicate claim detected");
            
            printf("  [AUDIT RULE] Duplicate claim detected - Claim ID %ld\n", 
                   existing->claim_id);
            
            return 0;  /* Audit failed */
        }
    }
    
    return 1;  /* No duplicate found */
}

/*
 * BUSINESS RULE: Fraud Risk Assessment
 * 
 * Rule: Flag claims for potential fraud based on patterns:
 * 1. Multiple high-value claims in short period
 * 2. Unusual procedure combinations
 * 3. Claims exceeding typical amounts
 * 
 * Business Rationale: Healthcare fraud costs billions annually
 */
int assess_fraud_risk(claim_t *c) {
    int risk_score = 0;
    
    /* Risk Factor 1: Very high billed amount compared to allowed */
    if (c->billed_amount > (c->allowed_amount * 3.0)) {
        risk_score += 30;
        printf("  [AUDIT WARNING] Billed amount significantly exceeds allowed amount\n");
    }
    
    /* Risk Factor 2: High value claim */
    if (c->flags & FLAG_HIGH_VALUE) {
        risk_score += 20;
    }
    
    /* Risk Factor 3: Multiple claims same day (check history) */
    int same_day_count = 0;
    for (int i = 0; i < claim_history_count; i++) {
        if (claim_history[i]->patient_id == c->patient_id &&
            claim_history[i]->date_of_service == c->date_of_service) {
            same_day_count++;
        }
    }
    if (same_day_count > 3) {
        risk_score += 25;
        printf("  [AUDIT WARNING] Multiple procedures same day (%d)\n", same_day_count);
    }
    
    /* If risk score exceeds threshold, flag for review */
    if (risk_score >= 50) {
        c->flags |= FLAG_FRAUD_RISK;
        printf("  [AUDIT RULE] Fraud risk flag set (score: %d)\n", risk_score);
        return 0;  /* Requires manual review */
    }
    
    return 1;  /* Passed fraud check */
}

/*
 * BUSINESS RULE: Medical Necessity Review
 * 
 * Rule: High-value claims require additional review to ensure
 * the procedure was medically necessary
 * 
 * Business Rationale: Ensure appropriate use of healthcare resources
 */
int review_medical_necessity(claim_t *c) {
    /* Only review high-value claims */
    if (!(c->flags & FLAG_HIGH_VALUE)) {
        return 1;  /* Not high value, no review needed */
    }
    
    printf("  [AUDIT RULE] Medical necessity review required for high-value claim\n");
    
    /* In real system, would check:
     * - Diagnosis supports procedure
     * - Procedure is appropriate for diagnosis
     * - Clinical guidelines followed
     * - Prior procedures tried
     */
    
    /* Simplified: Just flag for review */
    /* Real system would have complex medical logic here */
    
    return 1;  /* Assume passes for demo */
}

/*
 * BUSINESS RULE: Authorization Check
 * 
 * Rule: If procedure requires prior authorization, verify it exists
 */
int verify_authorization(claim_t *c) {
    if (c->flags & FLAG_REQUIRES_AUTH) {
        /* In real system, would check authorization database */
        printf("  [AUDIT RULE] Prior authorization check\n");
        
        /* For demo, assume authorization exists */
        /* Real system would reject if no auth found */
    }
    
    return 1;
}

/*
 * Master Audit Function
 * 
 * Runs all audit rules on a validated claim
 * This operates INDEPENDENTLY from the Edit module
 */
int audit_claim(claim_t *c) {
    printf("\n=== Auditing Claim %ld ===\n", c->claim_id);
    
    /* Only audit validated claims */
    if (c->status != STATUS_VALIDATED) {
        printf("  [AUDIT] Skipping - claim not validated\n");
        return 0;
    }
    
    /* Audit Rule 1: Duplicate detection */
    if (!check_duplicate_claim(c)) {
        c->status = STATUS_REJECTED;
        printf("  [AUDIT RESULT] REJECTED - Duplicate\n");
        return 0;
    }
    
    /* Audit Rule 2: Fraud assessment */
    if (!assess_fraud_risk(c)) {
        printf("  [AUDIT RESULT] FLAGGED - Manual review required\n");
        /* Don't reject, but flag for manual review */
    }
    
    /* Audit Rule 3: Medical necessity */
    if (!review_medical_necessity(c)) {
        printf("  [AUDIT RESULT] FLAGGED - Medical review required\n");
    }
    
    /* Audit Rule 4: Authorization */
    if (!verify_authorization(c)) {
        c->status = STATUS_REJECTED;
        c->error_code = ERR_NEEDS_AUTH;
        strcpy(c->error_message, "Missing prior authorization");
        printf("  [AUDIT RESULT] REJECTED - No authorization\n");
        return 0;
    }
    
    /* All audits passed */
    c->status = STATUS_APPROVED;
    printf("  [AUDIT RESULT] APPROVED\n");
    printf("=========================\n\n");
    
    return 1;
}

/*
 * Add claim to history (after processing)
 */
void add_to_claim_history(claim_t *c) {
    if (claim_history_count < 1000) {
        /* In real system, would store in database */
        claim_history[claim_history_count++] = c;
    }
}
