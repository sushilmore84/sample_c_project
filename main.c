#include "claim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/*
 * MAIN CLAIMS PROCESSING SYSTEM
 * 
 * This simulates the "manually run all day long" processes:
 * 1. LOAD - Load claims into system
 * 2. EDIT - Validate claims (validate_claim)
 * 3. AUDIT - Audit claims independently (audit_claim)
 * 4. RELEASE - Calculate COS and prepare for payment
 */

/* External functions from various modules */
extern void init_reference_data();
extern int validate_claim(claim_t *c);
extern int verify_network_status(claim_t *c, provider_t **provider_out);
extern double calculate_cos(claim_t *c, provider_t *provider);
extern double calculate_patient_responsibility(claim_t *c, patient_t *patient);
extern int audit_claim(claim_t *c);
extern void add_to_claim_history(claim_t *c);

/* Global claim storage */
static claim_t claims_batch[100];
static int batch_count = 0;

/*
 * PROCESS 1: LOAD CLAIMS
 * 
 * Simulates loading a batch of claims from submission system
 * This would typically read from database or file
 */
void load_claims_batch() {
    printf("\n");
    printf("=====================================================\n");
    printf("  LOAD PROCESS - Loading Claims Batch\n");
    printf("=====================================================\n\n");
    
    /* Create sample claims for testing */
    
    /* Claim 1: Emergency appendectomy at ER, in-network */
    claim_t *c1 = &claims_batch[batch_count++];
    c1->claim_id = 10001;
    c1->patient_id = 5001;
    c1->provider_id = 1001;  /* Dr. Smith - in network */
    strcpy(c1->procedure_code, "44950");  /* Appendectomy */
    strcpy(c1->diagnosis_code, "K35.80");  /* Acute appendicitis */
    c1->date_of_service = time(NULL) - (60 * 60 * 24 * 5);  /* 5 days ago */
    c1->facility_type = FACILITY_ER;  /* Emergency Room */
    c1->billed_amount = 12000.00;
    c1->status = STATUS_PENDING;
    c1->flags = 0;
    c1->received_date = time(NULL);
    
    /* Claim 2: Routine office visit, in-network */
    claim_t *c2 = &claims_batch[batch_count++];
    c2->claim_id = 10002;
    c2->patient_id = 5002;
    c2->provider_id = 1002;  /* Dr. Jones - in network */
    strcpy(c2->procedure_code, "99213");  /* Office visit */
    strcpy(c2->diagnosis_code, "Z00.00");  /* General exam */
    c2->date_of_service = time(NULL) - (60 * 60 * 24 * 10);  /* 10 days ago */
    c2->facility_type = FACILITY_OUTPATIENT;
    c2->billed_amount = 200.00;
    c2->status = STATUS_PENDING;
    c2->flags = 0;
    c2->received_date = time(NULL);
    
    /* Claim 3: Emergency dept visit, out-of-network */
    claim_t *c3 = &claims_batch[batch_count++];
    c3->claim_id = 10003;
    c3->patient_id = 5003;
    c3->provider_id = 1004;  /* Dr. Davis - OUT of network */
    strcpy(c3->procedure_code, "99285");  /* High complexity ER visit */
    strcpy(c3->diagnosis_code, "S06.0");  /* Head injury */
    c3->date_of_service = time(NULL) - (60 * 60 * 24 * 3);  /* 3 days ago */
    c3->facility_type = FACILITY_ER;
    c3->billed_amount = 5000.00;
    c3->status = STATUS_PENDING;
    c3->flags = 0;
    c3->received_date = time(NULL);
    
    /* Claim 4: Duplicate of Claim 1 (for testing duplicate detection) */
    claim_t *c4 = &claims_batch[batch_count++];
    *c4 = *c1;  /* Copy claim 1 */
    c4->claim_id = 10004;
    c4->billed_amount = 13000.00;  /* Slightly different amount */
    
    printf("Loaded %d claims into batch\n", batch_count);
}

/*
 * PROCESS 2: EDIT PROCESS
 * 
 * Runs validation on all pending claims
 * This is manually triggered by operators during the day
 */
void run_edit_process() {
    printf("\n");
    printf("=====================================================\n");
    printf("  EDIT PROCESS - Validating Claims\n");
    printf("=====================================================\n\n");
    
    for (int i = 0; i < batch_count; i++) {
        claim_t *c = &claims_batch[i];
        
        if (c->status != STATUS_PENDING) {
            continue;  /* Skip already processed claims */
        }
        
        printf("Editing Claim %ld...\n", c->claim_id);
        
        /* Run validation - this sets flags and status */
        if (validate_claim(c)) {
            printf("  Result: VALIDATED\n\n");
        } else {
            printf("  Result: REJECTED - %s\n\n", c->error_message);
        }
    }
}

/*
 * PROCESS 3: AUDIT PROCESS
 * 
 * Runs independently from Edit process
 * Checks for fraud, duplicates, medical necessity
 */
void run_audit_process() {
    printf("\n");
    printf("=====================================================\n");
    printf("  AUDIT PROCESS - Auditing Claims\n");
    printf("=====================================================\n\n");
    
    for (int i = 0; i < batch_count; i++) {
        claim_t *c = &claims_batch[i];
        
        /* Audit only validated claims */
        if (c->status != STATUS_VALIDATED) {
            continue;
        }
        
        audit_claim(c);
    }
}

/*
 * PROCESS 4: RELEASE PROCESS (COS Calculation)
 * 
 * Calculate final Cost of Service for approved claims
 * Prepare for payment
 */
void run_release_process() {
    printf("\n");
    printf("=====================================================\n");
    printf("  RELEASE PROCESS - Calculating COS\n");
    printf("=====================================================\n\n");
    
    patient_t dummy_patient = {0};  /* Simplified */
    
    for (int i = 0; i < batch_count; i++) {
        claim_t *c = &claims_batch[i];
        
        /* Only process approved claims */
        if (c->status != STATUS_APPROVED) {
            continue;
        }
        
        /* Get provider information */
        provider_t *provider = NULL;
        if (!verify_network_status(c, &provider)) {
            printf("  Error: Could not verify provider for Claim %ld\n", c->claim_id);
            continue;
        }
        
        /* Calculate COS - This is where business rules come together! */
        calculate_cos(c, provider);
        
        /* Calculate patient responsibility */
        calculate_patient_responsibility(c, &dummy_patient);
        
        /* Mark as ready for payment */
        c->status = STATUS_PAID;
        c->processed_date = time(NULL);
        strcpy(c->processed_by, "SYSTEM");
        
        /* Add to history */
        add_to_claim_history(c);
    }
}

/*
 * Print final summary
 */
void print_summary() {
    printf("\n");
    printf("=====================================================\n");
    printf("  PROCESSING SUMMARY\n");
    printf("=====================================================\n\n");
    
    int validated = 0, rejected = 0, approved = 0, paid = 0, flagged = 0;
    double total_cos = 0.0;
    
    for (int i = 0; i < batch_count; i++) {
        claim_t *c = &claims_batch[i];
        
        printf("Claim %ld:\n", c->claim_id);
        printf("  Procedure: %s\n", c->procedure_code);
        printf("  Facility: %s\n", 
               c->facility_type == FACILITY_ER ? "Emergency Room" : "Outpatient");
        printf("  Status: ");
        
        switch(c->status) {
            case STATUS_PENDING: printf("PENDING\n"); break;
            case STATUS_VALIDATED: printf("VALIDATED\n"); validated++; break;
            case STATUS_REJECTED: printf("REJECTED - %s\n", c->error_message); rejected++; break;
            case STATUS_APPROVED: printf("APPROVED\n"); approved++; break;
            case STATUS_PAID: printf("PAID\n"); paid++; break;
        }
        
        if (c->status == STATUS_PAID) {
            printf("  COS: $%.2f\n", c->cos);
            printf("  Patient Responsibility: $%.2f\n", c->patient_responsibility);
            total_cos += c->cos;
        }
        
        /* Print flags */
        if (c->flags) {
            printf("  Flags:");
            if (c->flags & FLAG_EMERGENCY) printf(" EMERGENCY");
            if (c->flags & FLAG_HIGH_VALUE) printf(" HIGH_VALUE");
            if (c->flags & FLAG_DUPLICATE) printf(" DUPLICATE");
            if (c->flags & FLAG_FRAUD_RISK) printf(" FRAUD_RISK");
            printf("\n");
            
            if (c->flags & (FLAG_DUPLICATE | FLAG_FRAUD_RISK)) {
                flagged++;
            }
        }
        
        printf("\n");
    }
    
    printf("-----------------------------------------------------\n");
    printf("Statistics:\n");
    printf("  Total Claims Processed: %d\n", batch_count);
    printf("  Validated: %d\n", validated);
    printf("  Approved: %d\n", approved);
    printf("  Paid: %d\n", paid);
    printf("  Rejected: %d\n", rejected);
    printf("  Flagged for Review: %d\n", flagged);
    printf("  Total COS: $%.2f\n", total_cos);
    printf("=====================================================\n\n");
}

/*
 * Main entry point
 */
int main() {
    printf("\n");
    printf("#####################################################\n");
    printf("#                                                   #\n");
    printf("#     CLAIMS PROCESSING SYSTEM - DEMO               #\n");
    printf("#     Simulating Daily Operations                   #\n");
    printf("#                                                   #\n");
    printf("#####################################################\n");
    
    /* Initialize system */
    printf("\nInitializing reference data...\n");
    init_reference_data();
    printf("System ready.\n");
    
    /* Simulate daily operations */
    /* These would be manually triggered by operators throughout the day */
    
    /* 9:00 AM - Load morning batch */
    load_claims_batch();
    
    /* 10:00 AM - Run edits */
    run_edit_process();
    
    /* 2:00 PM - Run audits */
    run_audit_process();
    
    /* 4:00 PM - Release for payment */
    run_release_process();
    
    /* End of day - Summary */
    print_summary();
    
    printf("\nProcessing complete. System ready for next batch.\n\n");
    
    return 0;
}
