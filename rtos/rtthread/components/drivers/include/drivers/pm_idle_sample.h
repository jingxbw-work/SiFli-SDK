#ifndef SIFLI_PM_IDLE_SAMPLE_H
#define SIFLI_PM_IDLE_SAMPLE_H

#if defined(SOC_SF32LB57X) && defined(SOC_BF0_HCPU) && defined(RT_USING_PM) && defined(RT_USING_FINSH)
#define SIFLI_PM_IDLE_SAMPLE_ENABLED

enum sifli_pm_idle_reject
{
    SIFLI_PM_IDLE_REQUEST,
    SIFLI_PM_IDLE_POLICY,
    SIFLI_PM_IDLE_DEVICE,
    SIFLI_PM_IDLE_DEADLINE,
    SIFLI_PM_IDLE_REJECT_COUNT
};

void sifli_pm_idle_sample_reject(enum sifli_pm_idle_reject reason, rt_ubase_t suspend_callback);
void sifli_pm_idle_sample_finish_wfe(void);
#endif

#endif
