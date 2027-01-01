#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "params.h"
#include "search.h"
#include "tt.h"

int multi_pv                  = MULTIPV_DEFAULT;
int hash                      = HASH_DEFAULT;

int lmr_base                  = LMR_BASE_DEFAULT;
int lmr_scaling               = LMR_SCALING_DEFAULT;
int lmr_pv_reduction          = LMR_PV_REDUCTION_DEFAULT;
int lmr_tactical_reduction    = LMR_TACTICAL_REDUCTION_DEFAULT;
int lmr_in_check_reduction    = LMR_IN_CHECK_REDUCTION_DEFAULT;
int lmr_gives_check_reduction = LMR_GIVES_CHECK_REDUCTION_DEFAULT;

int lmr_not_improving_bonus   = LMR_NOT_IMPROVING_BONUS_DEFAULT;

int nmp_base                  = NMP_BASE_DEFAULT;
int nmp_depth_scaling         = NMP_DEPTH_SCALING_DEFAULT;

int asp_base_delta            = ASP_BASE_DELTA_DEFAULT;
int asp_d2_step               = ASP_D2_STEP_DEFAULT;
int asp_d3_step               = ASP_D3_STEP_DEFAULT;

int rfp_margin                = RFP_MARGIN_DEFAULT;
int rfp_improving_margin      = RFP_IMPROVING_MARGIN_DEFAULT;

typedef struct {
    const char *name;
    int *ptr;
    int def;
    int min;
    int max;
} SpinOption;


static const SpinOption spin_options[] = {
    { "MultiPV",                &multi_pv,                  MULTIPV_DEFAULT,                   1, 30   },
    { "Hash",                   &hash,                      HASH_DEFAULT,                      1, 1024 },
    { "LMRBase",                &lmr_base,                  LMR_BASE_DEFAULT,                  0, 4096 },
    { "LMRScaling",             &lmr_scaling,               LMR_SCALING_DEFAULT,               0, 1024 },
    { "LMRPVReduction",         &lmr_pv_reduction,          LMR_PV_REDUCTION_DEFAULT,          0, 4096 },
    { "LMRTacticalReduction",   &lmr_tactical_reduction,    LMR_TACTICAL_REDUCTION_DEFAULT,    0, 4096 },
    { "LMRInCheckReduction",    &lmr_in_check_reduction,    LMR_IN_CHECK_REDUCTION_DEFAULT,    0, 4096 },
    { "LMRGivesCheckReduction", &lmr_gives_check_reduction, LMR_GIVES_CHECK_REDUCTION_DEFAULT, 0, 4096 },
    { "LMRNotImprovingBonus",   &lmr_not_improving_bonus,   LMR_NOT_IMPROVING_BONUS_DEFAULT,   0, 4096 },
    { "NMPBase",                &nmp_base,                  NMP_BASE_DEFAULT,                  0, 4096 },
    { "NMPDepthScaling",        &nmp_depth_scaling,         NMP_DEPTH_SCALING_DEFAULT,         0, 1024 },
    { "ASPBaseDelta",           &asp_base_delta,            ASP_BASE_DELTA_DEFAULT,            1, 1024 },
    { "ASPD2Step",              &asp_d2_step,               ASP_D2_STEP_DEFAULT,               1, 2048 },
    { "ASPD3Step",              &asp_d3_step,               ASP_D3_STEP_DEFAULT,               1, 4096 },
    { "RFPMargin",              &rfp_margin,                RFP_MARGIN_DEFAULT,                1, 200  },
    { "RFPImprovingMargin",     &rfp_improving_margin,      RFP_IMPROVING_MARGIN_DEFAULT,      1, 200  },
};


void print_spin_options() {

    int count = sizeof(spin_options) / sizeof(spin_options[0]);

    for (int i = 0; i < count; i++) {
        const SpinOption *option = &spin_options[i];

        printf("option name %s type spin default %d min %d max %d \n", 
                option->name, option->def, option->min, option->max);
    }
}

void set_option(char* command) {

    char* name_ptr = strstr(command, "name");
    char* value_ptr = strstr(command, "value");

    if (name_ptr == NULL || value_ptr == NULL)
        return;

    char name[64];
    if (sscanf(name_ptr, "name %63s", name) != 1)
        return;

    int value;
    if (sscanf(value_ptr, "value %d", &value) != 1)
        return;

    int count = sizeof(spin_options) / sizeof(spin_options[0]);

    for (int i = 0; i < count; i++) {
        const SpinOption *option = &spin_options[i];

        if (strcmp(name, option->name) == 0) {

            if (value < option->min || value > option->max)
                return;

            *option->ptr = value;

            if (strncmp(name, "LMR", 3) == 0)
                init_lmr_table();

            if (strncmp(name, "Hash", 4) == 0)
                init_tt();


            return;
        }
    }
}
