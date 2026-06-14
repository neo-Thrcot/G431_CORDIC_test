#include <stm32g431_sys.h>
#include <stm32g431_gpio.h>
#include <stm32g431_usart.h>

#include <stdio.h>
#include <math.h>

#define ARM_MATH_M4
extern "C" {
#include <arm_math.h>
}

#define IS_DISPLAY_RESULT	0

#define DEG_TO_RAD(x)		((x) * PI / 180.0f)
#define RAD_TO_DEG(x)		((x) * 180.0f / PI)

#define FLOAT_TO_Q31(x)		((int32_t)((x) * 2147483648.0f))
#define Q31_TO_FLOAT(x)		((int32_t)(x) / 2147483648.0f)

#define LD2					PB8

void USART2_Transmit_CmpltCallback(void);
void USART2_Receive_CmpltCallback(void);

uint64_t FloatCalcTest(void);
uint64_t MeasureMATH_sin_cos(void);
uint64_t MeasureDSP_sin_cos(void);
uint64_t MeasureCORDIC_sin_cos(void);

static bool usart2_tx_req	= false;
static bool usart2_tx_state = false;
static bool usart2_rx_req	= false;
static bool usart2_rx_state = false;

int main(void)
{
	RCC_Init();

	Serial.init(115200);
	Serial.setCallback(USART_TX_COMPLETE, USART2_Transmit_CmpltCallback);
	Serial.setCallback(USART_RX_COMPLETE, USART2_Receive_CmpltCallback);

	pinMode(LD2, OUTPUT);

	RCC->AHB1ENR |= RCC_AHB1ENR_CORDICEN;

	CORDIC->CSR = 0;
	CORDIC->CSR |= (CORDIC_CSR_NARGS 				|
					CORDIC_CSR_NRES 				|
					6UL << CORDIC_CSR_PRECISION_Pos |
					1UL << CORDIC_CSR_FUNC_Pos);

	while(1)
	{
		uint64_t duration[3];

		duration[0] = MeasureMATH_sin_cos();
		duration[1] = MeasureDSP_sin_cos();
		duration[2] = MeasureCORDIC_sin_cos();

		printf("math.h  duration=%ld\n", (long)duration[0]);
		printf("DSP     duration=%ld\n", (long)duration[1]);
		printf("CORDIC  duration=%ld\n", (long)duration[2]);

		delay_ms(5000);
	}

	return 0;
}

void USART2_Transmit_CmpltCallback(void)
{
	usart2_tx_state = true;
}

void USART2_Receive_CmpltCallback(void)
{
	usart2_rx_state = true;
}

uint64_t FloatCalcTest(void)
{
	uint64_t start, duration;

    volatile float x = 1.2345f;
    volatile float y = 2.3456f;
    volatile float z = 3.4567f;

    start = micros();
    for (uint32_t i = 0; i < 100000; i++) {
    	x = x * 1.0001f;
        y = y / 1.0002f;
        z = z * 1.0003f;
    }
    duration = micros() - start;

#if IS_DISPLAY_RESULT == 0
	(void)x;
	(void)y;
	(void)z;
#else
	putchar('\n');
	printf("x:%f y:%f z:%f\n", x, y, z);
#endif

    return duration;
}

uint64_t MeasureMATH_sin_cos(void)
{
	uint64_t start, duration;

	float table[2][360];
	float angle_rad;

	start = micros();
	for(uint32_t i = 0; i < 10000; i++) {
		for(int32_t j = -180; j < 180; j++) {
			angle_rad = DEG_TO_RAD(j);
			table[0][j+180] = sinf(angle_rad);
			table[1][j+180] = cosf(angle_rad);
		}
	}
	duration = micros() - start;

#if IS_DISPLAY_RESULT == 0
	(void)table;
#else
	putchar('\n');
	for(int32_t i = -180; i < 180; i++) {
		printf("theta=%4ld : ", i);
		printf("sin=%f cos=%f\n", table[0][i+180], table[1][i+180]);
	}
#endif

	return duration;
}

uint64_t MeasureDSP_sin_cos(void)
{
	uint64_t start, duration;

	float table[2][360];
	float angle_rad;

	start = micros();
	for(uint32_t i = 0; i < 10000; i++) {
		for(int32_t j = -180; j < 180; j++) {
			angle_rad = DEG_TO_RAD(j);
			arm_sin_cos_f32(angle_rad, &table[0][j+180], &table[1][j+180]);
		}
	}
	duration = micros() - start;

#if IS_DISPLAY_RESULT == 0
	(void)table;
#else
	putchar('\n');
	for(int32_t i = -180; i < 180; i++) {
		printf("theta=%4ld : ", i);
		printf("sin=%f cos=%f\n", table[0][i+180], table[1][i+180]);
	}
#endif

	return duration;
}

uint64_t MeasureCORDIC_sin_cos(void)
{
	uint64_t start, duration;

	float table[2][360];
	int32_t q31_angle, q31_m;

	q31_m = FLOAT_TO_Q31(1);

	start = micros();
	for(uint32_t i = 0; i < 10000; i++) {
		for(int32_t j = -180; j < 180; j++) {
			q31_angle = FLOAT_TO_Q31(j/180.0f);

			CORDIC->WDATA = q31_angle;
			CORDIC->WDATA = q31_m;
			while(!(CORDIC->CSR & CORDIC_CSR_RRDY));

			table[0][j+180] = Q31_TO_FLOAT(CORDIC->RDATA);
			table[1][j+180] = Q31_TO_FLOAT(CORDIC->RDATA);
		}
	}
	duration = micros() - start;

#if IS_DISPLAY_RESULT == 0
	(void)table;
#else
	putchar('\n');
	for(int32_t i = -180; i < 180; i++) {
		printf("theta=%4ld : ", i);
		printf("sin=%f cos=%f\n", table[0][i+180], table[1][i+180]);
	}
#endif

	return duration;
}
