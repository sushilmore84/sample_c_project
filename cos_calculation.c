#include "claim.h"
#include <stdio.h>

/*
 * COST OF SERVICE (COS) CALCULATION MODULE
 * 
 * This is where the FINAL fragments of business rules come together!
 * This module DEPENDS ON flags and data set by other modules.
 * 
 * Business Rule Fragment 4: Emergency Premium Application
 * Business Rule Fragment 5: Out-of-Network Adjustment
 * Business Rule Fragment 6: High Value Flag Setting
 */

/* External functions */
extern procedure_rate_t* get_procedure_rate(const char *proc_code);
extern int is_provider_in_network(provider_t *provider);
extern double get_provider_rate_multiplier(provider_t *provider);
extern int is_high_value_claim(double amount);

/*
 * Get base rate for a procedure
 * This is the starting point for all COS calculations
 */
static double get_base_rate(claim_t *c) {
    procedure_rate_t *rate = get_procedure_rate(c->procedure_code);
    
    if (rate == NULL) {
        return 0.0;  /* Should not happen if validation passed */
    }
    
    return rate->base_rate;
}

/*
 * BUSINESS RULE FRAGMENT 4: Emergency Premium Application
 * 
 * THE COMPLETE EMERGENCY PREMIUM RULE (spans 4 files!):
 * 
 * IF claim.facility_type == FACILITY_ER          (claim_validation.c)
 * AND claim.procedure_code IN emergency_list     (claim_validation.c)
 * AND provider.network_status == NETWORK_IN      (network_verification.c)
 * THEN base_cos = base_cos * 1.5                 (RIGHT HERE!)
 * 
 * Business Rationale: Emergency care requires 24/7 availability,
 * specialized equipment, and immediate response. The 50% premium
 * compensates providers for maintaining emergency capabilities.
 */
static double apply_emergency_premium(claim_t *c, double base_cos, provider_t *provider) {
    /* Check if emergency flag is set (from claim_validation.c) */
    if (!(c->flags & FLAG_EMERGENCY)) {
        return base_cos;  /* No emergency premium */
    }
    
    /* Check if provider is in-network (from network_verification.c) */
    if (!is_provider_in_network(provider)) {
        return base_cos;  /* Emergency premium only for in-network */
    }
    
    /* APPLY THE PREMIUM - This is the actual business rule action */
    double premium_cos = base_cos * 1.5;  /* 50% premium */
    
    printf("  [RULE APPLIED] Emergency Premium: $%.2f -> $%.2f (1.5x multiplier)\n", 
           base_cos, premium_cos);
    
    return premium_cos;
}

/*
 * BUSINESS RULE: Out-of-Network Penalty
 * 
 * Rule: If provider is out-of-network, reduce payment by 30%
 * 
 * Business Rationale: Out-of-network providers have no contracted rates,
 * so insurance pays less and patient pays more.
 */
static double apply_network_adjustment(claim_t *c, double base_cos, provider_t *provider) {
    if (provider == NULL) {
        return base_cos;
    }
    
    /* If in-network, use contracted rate multiplier */
    if (is_provider_in_network(provider)) {
        double adjusted = base_cos * get_provider_rate_multiplier(provider);
        return adjusted;
    }
    
    /* Out-of-network: 30% penalty */
    double penalty_cos = base_cos * 0.7;
    
    printf("  [RULE APPLIED] Out-of-Network Penalty: $%.2f -> $%.2f (0.7x multiplier)\n",
           base_cos, penalty_cos);
    
    return penalty_cos;
}

/*
 * BUSINESS RULE: High Value Claim Flag
 * 
 * Rule: If COS exceeds $10,000, flag for additional review
 * 
 * Business Rationale: High-value claims need additional scrutiny
 * to prevent fraud and ensure medical necessity.
 */
static void check_high_value_threshold(claim_t *c) {
    if (is_high_value_claim(c->cos)) {
        c->flags |= FLAG_HIGH_VALUE;
        printf("  [RULE APPLIED] High Value Flag Set: COS = $%.2f\n", c->cos);
    }
}

/*
 * BUSINESS RULE: Plan-Specific Adjustments
 * 
 * Rule: Different plan types have different coverage levels
 * - PPO: 80% coverage
 * - HMO: 90% coverage  
 * - EPO: 85% coverage
 */
static double apply_plan_adjustments(claim_t *c, double base_cos) {
    /* This would normally check patient's plan details */
    /* Simplified for demo */
    return base_cos;
}

/*
 * Master COS Calculation Function
 * 
 * This orchestrates all the business rules that affect COS.
 * Notice how it DEPENDS ON data set by other modules!
 */
double calculate_cos(claim_t *c, provider_t *provider) {
    printf("\n=== Calculating COS for Claim %ld ===\n", c->claim_id);
    
    /* Step 1: Get base rate from rate table */
    double base_cos = get_base_rate(c);
    printf("  Base Rate: $%.2f (Procedure: %s)\n", base_cos, c->procedure_code);
    
    /* Step 2: Apply emergency premium if applicable */
    /* This rule fragments across multiple files! */
    base_cos = apply_emergency_premium(c, base_cos, provider);
    
    /* Step 3: Apply network adjustments */
    /* Note: Emergency premium is applied BEFORE network adjustment */
    base_cos = apply_network_adjustment(c, base_cos, provider);
    
    /* Step 4: Apply plan-specific adjustments */
    base_cos = apply_plan_adjustments(c, base_cos);
    
    /* Step 5: Store final COS */
    c->cos = base_cos;
    c->allowed_amount = base_cos;
    
    /* Step 6: Check if high value (sets flag for audit) */
    check_high_value_threshold(c);
    
    printf("  Final COS: $%.2f\n", c->cos);
    printf("===================================\n\n");
    
    return c->cos;
}

/*
 * Calculate patient responsibility
 * 
 * Business Rule: Patient pays deductible + copay + coinsurance
 */
double calculate_patient_responsibility(claim_t *c, patient_t *patient) {
    double patient_pays = 0.0;
    
    /* Simplified calculation */
    /* Real system would check deductible met, out-of-pocket max, etc. */
    
    /* For out-of-network, patient pays 40% coinsurance */
    /* For in-network, patient pays 20% coinsurance */
    
    /* This is a placeholder - real logic is complex */
    patient_pays = c->cos * 0.20;  /* 20% coinsurance */
    
    c->patient_responsibility = patient_pays;
    
    return patient_pays;
}
