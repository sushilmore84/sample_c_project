#include "claim.h"
#include <string.h>

/*
 * NETWORK VERIFICATION MODULE
 * This module checks provider network status
 * 
 * Business Rule Fragment 3: Network Status Check
 * This is ANOTHER fragment of the Emergency Premium rule!
 * The emergency premium only applies if provider is IN-NETWORK
 */

/* External function */
extern provider_t* get_provider(int provider_id);

/*
 * BUSINESS RULE FRAGMENT 3: Network Status Determination
 * 
 * Rule: Determine if provider is in-network or out-of-network
 * This affects COS calculation (different rates for in/out network)
 * 
 * This is part of MULTIPLE business rules:
 * 1. Emergency Premium Rule (only applies to in-network)
 * 2. Out-of-Network Penalty Rule (30% reduction)
 */
int verify_network_status(claim_t *c, provider_t **provider_out) {
    provider_t *provider = get_provider(c->provider_id);
    
    if (provider == NULL) {
        c->error_code = ERR_INVALID_PROC;
        strcpy(c->error_message, "Provider not found");
        return 0;
    }
    
    /* Return provider for use by caller */
    if (provider_out != NULL) {
        *provider_out = provider;
    }
    
    /* Provider found and network status determined */
    return 1;
}

/*
 * BUSINESS RULE: Provider Specialty Verification
 * 
 * Rule: Verify provider specialty matches procedure type
 * (Simplified - real system would have complex matching rules)
 */
int verify_provider_specialty(claim_t *c, provider_t *provider) {
    /* In a real system, would check if provider specialty 
     * is appropriate for the procedure code */
    
    /* For emergency procedures, any provider can treat */
    if (c->flags & FLAG_EMERGENCY) {
        return 1;
    }
    
    /* Simplified check - just verify provider exists */
    return (provider != NULL);
}

/*
 * Check if provider is in-network
 * This is used by COS calculation to determine rates
 */
int is_provider_in_network(provider_t *provider) {
    if (provider == NULL) {
        return 0;
    }
    return (provider->network_status == NETWORK_IN);
}

/*
 * Get the provider's contract rate multiplier
 * Different providers have different contracted rates
 */
double get_provider_rate_multiplier(provider_t *provider) {
    if (provider == NULL) {
        return 1.0;
    }
    return provider->contract_rate_multiplier;
}
