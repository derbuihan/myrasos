.section .text

.global timer_get_frequency
timer_get_frequency:
    mrs x0, cntfrq_el0
    ret

.global timer_get_count
timer_get_count:
    mrs x0, cntpct_el0
    ret

.global timer_write_tval
timer_write_tval:
    msr cntp_tval_el0, x0
    isb
    ret

.global timer_write_ctl
timer_write_ctl:
    msr cntp_ctl_el0, x0
    isb
    ret
