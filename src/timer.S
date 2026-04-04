.section .text

.global timer_get_frequency
timer_get_frequency:
    mrs x0, cntfrq_el0
    ret

.global timer_get_count
timer_get_count:
    mrs x0, cntpct_el0
    ret
