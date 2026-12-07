# foc.c – Call Flow

## 1. Who calls FOC (task.c)

```mermaid
flowchart TD
    MAIN["main()"] -->|once| INIT["eng_foc_init()"]
    MAIN -->|loop| TM["eng_task_main()"]

    ISR["TIM2_IRQHandler (100 us)"] --> T100["eng_task_on_100us()"]
    T100 --> PWM100["vdg_pwm_on_100_us()"]
    T100 -->|"set flag u1sg_task_do_adc_cnv"| TM

    TM -->|"flag set"| ADC["ADC_TriggerFromPwmCycle()"]
    ADC --> CNV["eng_cnv_100us()"]
    CNV --> FOC["eng_foc_main()"]

    TM -->|"every 1 ms (max 5 catch-up)"| T1MS["eng_task_on_1ms()"]
    T1MS --> CNV1["eng_cnv_1ms()"]
    T1MS --> DRV["eng_drv_mng_1ms()"]
    T1MS --> LO["eng_foc_main_lo_pri()"]
```

## 2. eng_foc_main() – 100 us path

```mermaid
flowchart TD
    A["eng_foc_main()"] --> IN

    subgraph IN["INPUT"]
        I1["eng_cnv_get_phase_currents(u,v,w)"]
        I2["eng_cnv_get_throttle_centi_perc()"]
        I3["eng_hall_ang_est(angle)"]
        I4["eng_cnv_get_mtr_spd_rpm()"]
        I5["trq = s4g_foc_trq_cmd (from lo_pri)"]
    end

    IN --> CL["ens_foc_clarke_transform<br/>u,v -> alpha,beta"]
    CL --> PK["ens_foc_park_transform<br/>alpha,beta,angle -> Id,Iq,Is (+LPF)"]
    PK --> CR["ens_foc_curr_ref<br/>trq -> Iq_ref, Id_ref=0"]
    CR --> PI["eng_foc_curr_pi<br/>Iq/Id ref+fb -> Vq,Vd"]
    PI --> IP["ens_foc_inverse_park_transform<br/>Vd,Vq,angle -> Valpha,Vbeta"]
    IP --> SVM["ens_foc_svm<br/>Valpha,Vbeta -> duty U,V,W"]
    SVM --> SET["eng_pwm_set_duty(U,V,W)"]
    SET --> OUT["update global debug vars<br/>(s4g_foc_*)"]

    PK -.uses.-> SC["ens_foc_sin_q15 / ens_foc_cos_q15<br/>(360-pt table)"]
    IP -.uses.-> SC
    SVM -.uses.-> LIM["ens_foc_limit_duty<br/>clamp 0..10000"]
```

## 3. eng_foc_curr_pi() – state machine

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> OPEN_LOOP: next call (default)
    IDLE --> CLOSED_LOOP: PWM enabled and |rpm| > 80
    IDLE --> OPEN_LOOP: PWM enabled and |rpm| <= 80

    OPEN_LOOP --> IDLE: PWM disabled
    OPEN_LOOP --> CLOSED_LOOP: |rpm| > 80 (FOC_PI_CLOSE_LOOP_IN_RPM)

    CLOSED_LOOP --> IDLE: PWM disabled
    CLOSED_LOOP --> OPEN_LOOP: |rpm| <= 40 (FOC_PI_OPEN_LOOP_IN_RPM)
```

| State | Function called | Behaviour |
|---|---|---|
| IDLE | – (no output computed) | Vq/Vd are left unchanged (0 from init) |
| OPEN_LOOP | `eng_foc_curr_pi_open_loop` | PI on Is magnitude (`s4s_foc_is_mag_from_dq`), Vd = 0 |
| CLOSED_LOOP | `eng_foc_curr_pi_close_loop` | Separate PI for Iq→Vq and Id→Vd, anti-windup by back-calculation |

When PWM is disabled both PI functions reset their integrators and output 0.

## 4. eng_foc_main_lo_pri() – 1 ms path

```mermaid
flowchart LR
    L["eng_foc_main_lo_pri()"] --> R["ens_foc_trq_ref()"]
    R --> M["eng_com_interp2d_s2<br/>(rpm_abs, tps) on s2sv_foc_trq_map_cnm"]
    M --> T["s4g_foc_trq_cmd"]
    T -.read next 100 us cycle.-> F["eng_foc_main()"]
```

## Notes

- Execution context: `eng_foc_main()` runs in `eng_task_main()` (main loop), **not** in the TIM2 ISR. The ISR only updates PWM CCR and sets the flag.
- `s4g_foc_trq_cmd` is the hand-off variable between the 1 ms and 100 us paths.
- `eng_foc_init()` clears all states/integrators and sets `enum_foc_ctrl_state = IDLE`.
