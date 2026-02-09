#include "claim.h"
#include <time.h>
#include <string.h>

/*
 * CLAIM VALIDATION MODULE
 * This module contains PART of the business rules for validating claims.
 * Business Rule Fragment 1: Emergency Facility Detection
 * Business Rule Fragment 2: Date Validation
 */

/* External functions from reference_data.c */
extern int is_emergency_procedure(const char *proc_code);
extern procedure_rate_t* get_procedure_rate(const char *proc_code);

/*
 * BUSINESS RULE FRAGMENT 1: Emergency Facility Detection
 * 
 * Rule: If a claim is from an Emergency Room facility, set the EMERGENCY flag
 * This flag will be used later by the COS calculation module
 * 
 * Location: This is the FIRST fragment of the Emergency Premium rule
 * The complete rule spans multiple files!
 */
int validate_emergency_facility(claim_t *c) {
    if (c->facility_type == FACILITY_ER) {
        /* Set emergency flag - this affects COS calculation later */
        c->flags |= FLAG_EMERGENCY;
        return 1;
    }
    return 0;
}

/*
 * BUSINESS RULE FRAGMENT 2: Emergency Procedure Verification
 * 
 * Rule: Verify that the procedure code is on the approved emergency list
 * This works together with validate_emergency_facility()
 * 
 * Location: This is the SECOND fragment of the Emergency Premium rule
 */
int verify_emergency_procedure(claim_t *c) {
    /* Check if procedure is in emergency procedures table (in-memory lookup) */
    if (is_emergency_procedure(c->procedure_code)) {
        return 1;  /* Valid emergency procedure */
    }
    return 0;
}

/*
 * BUSINESS RULE: Date of Service Validation
 * 
 * Rule: Service date must be:
 * 1. Not in the future
 * 2. Within 365 days of submission (timely filing)
 */
int validate_date_of_service(claim_t *c) {
    time_t now = time(NULL);
    
    /* Check if date is in future */
    if (c->date_of_service > now) {
        c->error_code = ERR_INVALID_DATE;
        strcpy(c->error_message, "Date of service cannot be in the future");
        return 0;
    }
    
    /* Check timely filing - must be within 365 days */
    double days_diff = difftime(now, c->date_of_service) / (60 * 60 * 24);
    if (days_diff > 365) {
        c->error_code = ERR_INVALID_DATE;
        strcpy(c->error_message, "Claim filed too late - beyond 365 day limit");
        return 0;
    }
    
    return 1;  /* Valid date */
}

/*
 * BUSINESS RULE: Procedure Code Validation
 * 
 * Rule: Procedure code must exist in our rate table
 */
int validate_procedure_code(claim_t *c) {
    procedure_rate_t *rate = get_procedure_rate(c->procedure_code);
    
    if (rate == NULL) {
        c->error_code = ERR_INVALID_PROC;
        strcpy(c->error_message, "Invalid procedure code");
        return 0;
    }
    
    /* Check if procedure requires prior authorization */
    if (rate->requires_auth) {
        c->flags |= FLAG_REQUIRES_AUTH;
        /* In a real system, would check auth database here */
    }
    
    return 1;  /* Valid procedure */
}

/*
 * Master validation function - orchestrates all validations
 * This is called during the EDIT process
 */
int validate_claim(claim_t *c) {
    /* Validation 1: Date */
    if (!validate_date_of_service(c)) {
        c->status = STATUS_REJECTED;
        return 0;
    }
    
    /* Validation 2: Procedure code */
    if (!validate_procedure_code(c)) {
        c->status = STATUS_REJECTED;
        return 0;
    }
    
    /* Validation 3: Emergency facility check */
    /* This sets the FLAG_EMERGENCY which is used later in COS calculation */
    validate_emergency_facility(c);
    
    /* Validation 4: Emergency procedure check */
    /* Both emergency facility AND emergency procedure must be true */
    /* for emergency premium to apply (but that logic is elsewhere!) */
    if (c->flags & FLAG_EMERGENCY) {
        if (!verify_emergency_procedure(c)) {
            /* It's ER facility but not emergency procedure - remove flag */
            c->flags &= ~FLAG_EMERGENCY;
        }
    }
    
    /* All validations passed */
    c->status = STATUS_VALIDATED;
    return 1;
}
