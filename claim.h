#ifndef CLAIM_H
#define CLAIM_H

#include <stdint.h>
#include <time.h>

/* Facility Types */
#define FACILITY_OUTPATIENT 1
#define FACILITY_INPATIENT  2
#define FACILITY_ER         3
#define FACILITY_CLINIC     4

/* Claim Status */
#define STATUS_PENDING      0
#define STATUS_VALIDATED    1
#define STATUS_APPROVED     2
#define STATUS_REJECTED     3
#define STATUS_PAID         4

/* Network Status */
#define NETWORK_IN          1
#define NETWORK_OUT         2
#define NETWORK_UNKNOWN     0

/* Claim Flags - Business rules set these */
#define FLAG_EMERGENCY      0x0001
#define FLAG_HIGH_VALUE     0x0002
#define FLAG_REQUIRES_AUTH  0x0004
#define FLAG_DUPLICATE      0x0008
#define FLAG_FRAUD_RISK     0x0010

/* Error Codes */
#define ERR_NONE            0
#define ERR_INVALID_DATE    1
#define ERR_NO_COVERAGE     2
#define ERR_INVALID_PROC    3
#define ERR_DUPLICATE       4
#define ERR_NEEDS_AUTH      5

/* Patient Structure */
typedef struct {
    int patient_id;
    char name[100];
    int age;
    char plan_type[20];     /* PPO, HMO, EPO */
    int plan_active;
    double deductible_remaining;
    double out_of_pocket_max;
} patient_t;

/* Provider Structure */
typedef struct {
    int provider_id;
    char name[100];
    char specialty[50];
    int network_status;     /* NETWORK_IN, NETWORK_OUT */
    double contract_rate_multiplier;  /* 1.0 for standard, varies by contract */
} provider_t;

/* Claim Structure - Main entity that flows through the system */
typedef struct {
    /* Identifiers */
    long claim_id;
    int patient_id;
    int provider_id;
    
    /* Service Details */
    char procedure_code[10];    /* CPT code, e.g., "44950" for appendectomy */
    char diagnosis_code[10];    /* ICD-10 code */
    time_t date_of_service;
    int facility_type;          /* FACILITY_ER, etc. */
    
    /* Financial */
    double billed_amount;       /* What provider billed */
    double allowed_amount;      /* What insurance allows */
    double cos;                 /* Cost of Service - final payment amount */
    double patient_responsibility;
    
    /* Processing State */
    int status;                 /* STATUS_PENDING, etc. */
    uint16_t flags;             /* Business rule flags */
    int error_code;
    char error_message[256];
    
    /* Audit Trail */
    time_t received_date;
    time_t processed_date;
    char processed_by[50];
} claim_t;

/* Procedure Rate Structure - for lookups */
typedef struct {
    char proc_code[10];
    double base_rate;
    int is_emergency;
    int requires_auth;
    char description[100];
} procedure_rate_t;

#endif /* CLAIM_H */
