#include "claim.h"
#include <stdlib.h>
#include <string.h>

/* 
 * This file simulates reference data that would typically be loaded 
 * from a database at system startup. Business rules depend on these tables.
 */

/* Emergency Procedures Table - Used by business rules */
static const char* emergency_procedures[] = {
    "99281",  /* Emergency dept visit */
    "99282",  /* Emergency dept visit */
    "99283",  /* Emergency dept visit */
    "99284",  /* Emergency dept visit */
    "99285",  /* Emergency dept visit */
    "44950",  /* Appendectomy */
    "35301",  /* Heart valve surgery */
    "36415",  /* Emergency blood draw */
    "43752",  /* Emergency gastric intubation */
    "92950",  /* Cardiopulmonary resuscitation */
    NULL
};

/* Procedure Rates Table - Sorted for binary search */
static procedure_rate_t procedure_rates[] = {
    {"36415", 50.00, 1, 0, "Routine venipuncture"},
    {"43752", 800.00, 1, 0, "Gastric intubation"},
    {"44950", 8000.00, 1, 0, "Appendectomy"},
    {"92950", 1500.00, 1, 0, "CPR"},
    {"99201", 100.00, 0, 0, "Office visit new patient"},
    {"99202", 150.00, 0, 0, "Office visit new patient"},
    {"99203", 200.00, 0, 0, "Office visit new patient"},
    {"99211", 75.00, 0, 0, "Office visit established"},
    {"99212", 100.00, 0, 0, "Office visit established"},
    {"99213", 150.00, 0, 0, "Office visit established"},
    {"99214", 200.00, 0, 0, "Office visit established"},
    {"99215", 250.00, 0, 0, "Office visit established"},
    {"99281", 300.00, 1, 0, "Emergency dept visit"},
    {"99282", 500.00, 1, 0, "Emergency dept visit"},
    {"99283", 800.00, 1, 0, "Emergency dept visit"},
    {"99284", 1200.00, 1, 0, "Emergency dept visit"},
    {"99285", 2000.00, 1, 0, "Emergency dept visit"}
};

static int num_procedure_rates = sizeof(procedure_rates) / sizeof(procedure_rate_t);

/* High Value Threshold - Business rule uses this */
#define HIGH_VALUE_THRESHOLD 10000.00

/* Provider Network List - Simulated */
static provider_t network_providers[] = {
    {1001, "Dr. Smith", "Emergency Medicine", NETWORK_IN, 1.0},
    {1002, "Dr. Jones", "Family Medicine", NETWORK_IN, 1.0},
    {1003, "Dr. Brown", "Surgery", NETWORK_IN, 1.0},
    {1004, "Dr. Davis", "Cardiology", NETWORK_OUT, 0.7},
    {1005, "Dr. Wilson", "Emergency Medicine", NETWORK_IN, 1.0},
    {1006, "Dr. Taylor", "Orthopedics", NETWORK_OUT, 0.7}
};

static int num_providers = sizeof(network_providers) / sizeof(provider_t);

/* Comparison function for binary search */
static int compare_proc_code(const void *a, const void *b) {
    return strcmp(((procedure_rate_t*)a)->proc_code, ((procedure_rate_t*)b)->proc_code);
}

/* Initialize reference tables - called at startup */
void init_reference_data() {
    /* Sort procedure rates for binary search */
    qsort(procedure_rates, num_procedure_rates, 
          sizeof(procedure_rate_t), compare_proc_code);
}

/* Check if procedure is in emergency list - Binary search simulation */
int is_emergency_procedure(const char *proc_code) {
    for (int i = 0; emergency_procedures[i] != NULL; i++) {
        if (strcmp(emergency_procedures[i], proc_code) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Get procedure rate - Binary search */
procedure_rate_t* get_procedure_rate(const char *proc_code) {
    procedure_rate_t key;
    strncpy(key.proc_code, proc_code, sizeof(key.proc_code) - 1);
    
    return (procedure_rate_t*)bsearch(&key, procedure_rates, num_procedure_rates,
                                      sizeof(procedure_rate_t), compare_proc_code);
}

/* Get provider information */
provider_t* get_provider(int provider_id) {
    for (int i = 0; i < num_providers; i++) {
        if (network_providers[i].provider_id == provider_id) {
            return &network_providers[i];
        }
    }
    return NULL;
}

/* Check if amount exceeds high value threshold */
int is_high_value_claim(double amount) {
    return (amount > HIGH_VALUE_THRESHOLD);
}
