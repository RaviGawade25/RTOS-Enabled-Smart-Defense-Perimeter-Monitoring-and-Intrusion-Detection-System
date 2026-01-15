#include <LPC17xx.h>
#include <RTL.h>
#include <stdio.h>

/* ================= CONFIG ================= */
#define ULTRA_THRESHOLD_CM 30
#define GAS_THRESHOLD      600

/* ================= RTOS OBJECTS ================= */
OS_TID t_ultra, t_gas, t_control;
OS_EVENT evt_danger;

/* ================= GLOBALS ================= */
volatile int distance_cm = 0;
volatile int gas_value = 0;

/* ================= FUNCTION PROTOTYPES ================= */
void init_gpio(void);
void init_adc(void);
void init_pwm_servo(void);
void init_ext_interrupt(void);
int  read_ultrasonic(void);
int  read_gas_sensor(void);
void buzzer_on(void);
void buzzer_off(void);

/* ================= TASK DECLARATIONS ================= */
__task void ultrasonic_task(void);
__task void gas_task(void);
__task void control_task(void);

/* ================= MAIN ================= */
int main(void)
{
    SystemInit();
    init_gpio();
    init_adc();
    init_pwm_servo();
    init_ext_interrupt();

    os_evt_init(&evt_danger);

    os_sys_init(control_task);
    return 0;
}

/* ================= CONTROL TASK ================= */
__task void control_task(void)
{
    t_ultra = os_tsk_create(ultrasonic_task, 1);
    t_gas   = os_tsk_create(gas_task, 1);

    while (1)
    {
        os_evt_wait_or(0x01, 0x02, 0x03, 0xFFFF);

        if (distance_cm < ULTRA_THRESHOLD_CM || gas_value > GAS_THRESHOLD)
        {
            buzzer_on();     // DANGER
        }
        else
        {
            buzzer_off();    // SAFE
        }
    }
}

/* ================= ULTRASONIC TASK ================= */
__task void ultrasonic_task(void)
{
    while (1)
    {
        distance_cm = read_ultrasonic();
        os_evt_set(0x01, evt_danger);
        os_dly_wait(20);
    }
}

/* ================= GAS TASK ================= */
__task void gas_task(void)
{
    while (1)
    {
        gas_value = read_gas_sensor();
        os_evt_set(0x02, evt_danger);
        os_dly_wait(50);
    }
}

/* ================= HARDWARE FUNCTIONS ================= */

void init_gpio(void)
{
    LPC_GPIO0->FIODIR |= (1 << 22); // Buzzer
}

void init_adc(void)
{
    LPC_SC->PCONP |= (1 << 12);
    LPC_ADC->ADCR = (1 << 2) | (4 << 8) | (1 << 21);
}

void init_pwm_servo(void)
{
    LPC_SC->PCONP |= (1 << 6);
    LPC_PWM1->MR0 = 20000;
    LPC_PWM1->MR1 = 1500;
    LPC_PWM1->LER = (1 << 0) | (1 << 1);
    LPC_PWM1->PCR = (1 << 9);
    LPC_PWM1->TCR = (1 << 0) | (1 << 3);
}

int read_ultrasonic(void)
{
    // Placeholder logic for demo
    return 25; // cm
}

int read_gas_sensor(void)
{
    LPC_ADC->ADCR |= (1 << 24);
    while (!(LPC_ADC->ADGDR & (1U << 31)));
    return (LPC_ADC->ADGDR >> 4) & 0xFFF;
}

void buzzer_on(void)
{
    LPC_GPIO0->FIOSET = (1 << 22);
}

void buzzer_off(void)
{
    LPC_GPIO0->FIOCLR = (1 << 22);
}

/* ================= EXTERNAL INTERRUPT ================= */
void EINT0_IRQHandler(void)
{
    buzzer_off(); // emergency reset
    LPC_SC->EXTINT = 1;
}
