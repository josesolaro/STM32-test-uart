
#include "main.h"
volatile uint8_t send_uart = 0;

//target destination when the interrupt happens, this is mapped on startup_xxx.s
void TIM4_IRQHandler(void){
	//clear triggered interrupt
	TIM4->SR &= ~TIM_SR_UIF;
	send_uart = 1;
}


void configure_peripheric_clocks();
void configure_timer4();
void configure_portc();
void configure_uart1();


int main(void)
{

	configure_peripheric_clocks();
	configure_portc();
	configure_timer4();
	configure_uart1();

	//enable interrupts
	NVIC_EnableIRQ(TIM4_IRQn);
	//NVIC->ISER[(((uint32_t)IRQn) >> 5UL)] = (uint32_t)(1UL << (((uint32_t)IRQn) & 0x1FUL))
	//NVIC->ISER[0] = 0b01000000000000000000000000000000;
	NVIC_SetPriority(TIM4_IRQn, 1);

	//Initial state
	GPIOC->BSRR = (1U << 13);

	while (1)
	{
		//Wait For Interrupt
		__WFI();

		if(GPIOC->ODR & GPIO_ODR_ODR13)
		{
			GPIOC->BSRR = (1U << 29);
		}
		else
		{
			GPIOC->BSRR = (1U << 13);
		}

		if (send_uart == 1 && USART1->SR & USART_SR_TXE)
		{
			send_uart = 0;
			USART1->DR = 0x55; // 01010101
		}

	}

}

void configure_peripheric_clocks()
{
	//peripheral clock enable register -> IOPC (bit 4)A
	RCC->APB2ENR |= (1U << 4);
	//enable timer clock
	RCC->APB1ENR |= (1U << 2);
	//enable uart1
	RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
	RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;
	//enable clock IOPA
	RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;

}

void configure_portc()
{

	//MODE 01 -> output mode max 10MHz
	GPIOC->CRH |= (1U << 20);
	GPIOC->CRH &= ~(1U << 21);

	//CNF (CoNFig) 00 -> general purpose output push pull
	GPIOC->CRH &= ~(1U << 23);
	GPIOC->CRH &= ~(1U << 22);
}

void configure_timer4()
{
	//TIMER 4 CONFIG
	//disable timer, good practice
	//TIM4->CR1 &= ~TIM_CR1_CEN;

	//counter init, good practice
	//TIM4->CNT = 0;

	//every 1seg
	TIM4->PSC = (uint16_t)799;
	TIM4->ARR = (uint16_t)9999;

	//force update event to reload new PSC ARR values, good practice
	//TIM4->EGR = TIM_EGR_UG;

	//clear interrupt
	//TIM4->SR &= ~TIM_SR_UIF;

	//DMA and interrupt enable register, enable interrupt
	TIM4->DIER |= TIM_DIER_UIE;

	//enable timer
	TIM4->CR1 |= TIM_CR1_CEN;
}

void configure_uart1()
{
	//afio remapping
	AFIO->MAPR &= ~AFIO_MAPR_USART1_REMAP;

	//tx pin PA9

	//clear all
	GPIOA->CRH &= ~(GPIO_CRH_MODE9 | GPIO_CRH_CNF9);
	//CNFy[1:0] == 10;
	GPIOA->CRH &= ~GPIO_CRH_CNF9_0;
	GPIOA->CRH |= GPIO_CRH_CNF9_1;
	//GPIOA->CRH &= ~GPIO_CRH_CNF9_1;;

	//MODE[1:0] = 01;
	GPIOA->CRH |= GPIO_CRH_MODE9_0 | GPIO_CRH_MODE9_1;

	//8 data bits
	USART1->CR1 &= ~USART_CR1_M;
	//1 bit stop
	USART1->CR2 &= ~USART_CR2_STOP_0;
	USART1->CR2 &= ~USART_CR2_STOP_1;
	//disable DMA TX
	USART1->CR3 &= ~USART_CR3_DMAT;
	//USARTDIV 4.34
	//fraction = 5
	//mantissa = 4
	USART1->BRR =  0x0045;
	//transmit enable
	USART1->CR1 |= USART_CR1_TE;

	//enable usart1
	USART1->CR1 |= USART_CR1_UE;

}
