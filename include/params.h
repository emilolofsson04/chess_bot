#ifndef PARAMS_H
#define PARAMS_H

#define MULTIPV_DEFAULT                   1
#define HASH_DEFAULT                      16

#define PARAMETER_SCALING                 1024

#define LMR_BASE_DEFAULT                  512
#define LMR_SCALING_DEFAULT               512
#define LMR_PV_REDUCTION_DEFAULT          2048
#define LMR_TACTICAL_REDUCTION_DEFAULT    2048
#define LMR_IN_CHECK_REDUCTION_DEFAULT    1024
#define LMR_GIVES_CHECK_REDUCTION_DEFAULT 1024

#define LMR_NOT_IMPROVING_BONUS_DEFAULT   512

#define NMP_BASE_DEFAULT                  2048
#define NMP_DEPTH_SCALING_DEFAULT         341

#define ASP_BASE_DELTA_DEFAULT            10
#define ASP_D2_STEP_DEFAULT               25
#define ASP_D3_STEP_DEFAULT               35

#define RFP_MARGIN_DEFAULT                100
#define RFP_IMPROVING_MARGIN_DEFAULT      65



extern int multi_pv;
extern int hash;

extern int lmr_base;
extern int lmr_scaling;
extern int lmr_pv_reduction;
extern int lmr_tactical_reduction;
extern int lmr_in_check_reduction;
extern int lmr_gives_check_reduction;

extern int lmr_not_improving_bonus;

extern int nmp_base;
extern int nmp_depth_scaling;

extern int asp_base_delta;
extern int asp_d2_step;
extern int asp_d3_step;

extern int rfp_margin;
extern int rfp_improving_margin;

void print_spin_options();
void set_option(char* command);




#endif
