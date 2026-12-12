#ifndef KOSTRACK_PAYMENT_H
#define KOSTRACK_PAYMENT_H

typedef struct {
    int id;
    int invoice_id;
    int tenant_id;
    long long amount;
    char paid_at[11];
    char method[16];
    char status[16];
} Payment;

int payment_create(int invoice_id, long long amount, const char *paid_at,
                   const char *method);

#endif
