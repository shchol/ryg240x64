/*
 * ryg24064.c
 *
 *  Created on: Oct 31, 2025
 *      Author: o.shcerbina
 */

#include "main.h"
#include "u8g2.h"
#include "cmsis_os.h"
//#include "FreeRTOS.h"

osThreadId ledDrawTaskHandle;
static u8g2_t u8g2;

extern SPI_HandleTypeDef hspi1;
extern DMA_HandleTypeDef hdma_spi1_tx;

static const u8x8_display_info_t u8x8_st75256_ryg24064_display_info =
{
  /* chip_enable_level = */ 0,
  /* chip_disable_level = */ 1,

  /* post_chip_enable_wait_ns = */ 20,
  /* pre_chip_disable_wait_ns = */ 20,
  /* reset_pulse_width_ms = */ 5,
  /* post_reset_wait_ms = */ 155, 		/**/
  /* sda_setup_time_ns = */ 25,		/* */
  /* sck_pulse_width_ns = */ 45,	/*  */
  /* sck_clock_hz = */ 2000000UL,	/* since Arduino 1.6.0, the SPI bus speed in Hz. Should be  1000000000/sck_pulse_width_ns */
  /* spi_mode = */ 0,		/* active high, rising edge */
  /* i2c_bus_clock_100kHz = */ 4,	/* 400KHz */
  /* data_setup_time_ns = */ 30,
  /* write_pulse_width_ns = */ 35,
  /* tile_width = */30,
  /* tile_height = */ 8,
  /* default_x_offset = */0,	/*  x offset in flipmode 0 */
  /* flipmode_x_offset = */ 0,		/* */
  /* pixel_width = */ 240,
  /* pixel_height = */ 64
};

/* not a real power down for the st75256... just a display off */
static const uint8_t u8x8_d_st75256_ryg24064_powersave0_seq[] = {
  U8X8_START_TRANSFER(),             	/* enable chip, delay is part of the transfer start */
  U8X8_C( 0x030 ),				/* select 00 commands */
  U8X8_C( 0x94 ),				/* sleep out */
  U8X8_DLY(10),
  U8X8_C( 0xaf ),				/* display on */
  U8X8_END_TRANSFER(),             	/* disable chip */
  U8X8_END()             			/* end of sequence */
};

static const uint8_t u8x8_d_st75256_ryg24064_powersave1_seq[] = {
  U8X8_START_TRANSFER(),             	/* enable chip, delay is part of the transfer start */
  U8X8_C( 0x030 ),				/* select 00 commands */
  U8X8_C( 0xae ),				/* display off */
  U8X8_C( 0x95 ),				/* sleep in */
  U8X8_END_TRANSFER(),             	/* disable chip */
  U8X8_END()             			/* end of sequence */
};


static const uint8_t u8x8_d_st75256_ryg24064_init_seq[] = {
  U8X8_START_TRANSFER(),             	/* enable chip, delay is part of the transfer start */

  U8X8_DLY(20),
  U8X8_C(0x30),						// Extension command 1
  U8X8_C(0x94),						//sleep out

  U8X8_DLY(20),

  U8X8_C(0x31), 					//Extension Command 2
  U8X8_CA(0xD7,0x9F),
  	  	  	  	  	  	  	  	  	  	  	  	//Disable Auto Read

  U8X8_C(0x32),								//Analog Circuit Set
  U8X8_A(0x00),
  U8X8_A(0x01),
  U8X8_A(0x05),								// bias = 9 affects brightness max

  U8X8_C(0x20),		//	Power Control
  U8X8_A(0x00),		//VB ON ; VR,VF ON
  U8X8_A(0x03),
  U8X8_A(0x04),
  U8X8_A(0x08),
  U8X8_A(0x08),
  U8X8_A(0x08),
  U8X8_A(0x0F),
  U8X8_A(0x10),
  U8X8_A(0x12),
  U8X8_A(0x13),
  U8X8_A(0x15),
  U8X8_A(0x16),
  U8X8_A(0x16),
  U8X8_A(0x16),
  U8X8_A(0x1B),
  U8X8_A(0x1E),

  U8X8_C(0x30),					// Extension command 1
  U8X8_C(0xD1),
  U8X8_CA( 0xbc, 0x00 ),
  U8X8_A(0xA6),

  U8X8_C(0xCA),
  U8X8_A(0x00),
  U8X8_A(0x3F),
  U8X8_A(0x00),


  U8X8_CA( 0x0f0, 0x010 ),		/* monochrome mode  = 0x010*/



  U8X8_C( 0x030 ),					/* select 00 commands */
  U8X8_CAA( 0x81, 57, 0x02 ),			/* Volume control */

  U8X8_CA( 0x020, 0x00b ),		/* Power control: Regulator, follower & booster on */


  U8X8_C(0x31),						//Extension Command 2
  U8X8_C(0xF0),
  U8X8_A(0x18),
  U8X8_A(0x18),
  U8X8_A(0x18),
  U8X8_A(0x18),

  U8X8_C(0x30),						// Extension command 1
  U8X8_C(0x0C),
  U8X8_C(0xAF),						// Display On

  U8X8_DLY(100),

  U8X8_END_TRANSFER(),             	/* disable chip */
  U8X8_END()             			/* end of sequence */
};

static const uint8_t u8x8_d_st75256_ryg24064_flip0_seq[] = {
  U8X8_START_TRANSFER(),             	/* enable chip, delay is part of the transfer start */
  U8X8_C( 0x030 ),				/* select 00 commands */
  U8X8_CA( 0xbc, 0x00 ),			/* data scan dir */
  U8X8_A( 0xa6 ),				/* ??? */

  //U8X8_C( 0x030 ),				/* select 00 commands */
  U8X8_C( 0x00c ),				/* data format LSB top */
  U8X8_END_TRANSFER(),             	/* disable chip */
  U8X8_END()             			/* end of sequence */
};

static const uint8_t u8x8_d_st75256_ryg24064_flip1_seq[] = {
  U8X8_START_TRANSFER(),             	/* enable chip, delay is part of the transfer start */
  U8X8_C( 0x030 ),				/* select 00 commands */
  U8X8_CA( 0xbc, 0x03 ),			/* data scan dir */
  U8X8_A( 0xa6 ),				/* ??? */

  //U8X8_C( 0x030 ),				/* select 00 commands */
  U8X8_C( 0x008 ),				/* data format MSB top */
  U8X8_END_TRANSFER(),             	/* disable chip */
  U8X8_END()             			/* end of sequence */
};


static uint8_t u8x8_d_st75256_ryg24064_generic(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr)
{
  uint8_t x, c;
  uint8_t *ptr;
  switch(msg)
  {
    /* handled by the calling function
    case U8X8_MSG_DISPLAY_SETUP_MEMORY:
      u8x8_d_helper_display_setup_memory(u8x8, &u8x8_st75256_256x128_display_info);
      break;
    */
    /* handled by the calling function
    case U8X8_MSG_DISPLAY_INIT:
      u8x8_d_helper_display_init(u8x8);
      u8x8_cad_SendSequence(u8x8, u8x8_d_st75256_256x128_init_seq);
      break;
    */
    case U8X8_MSG_DISPLAY_SET_POWER_SAVE:
      if ( arg_int == 0 )
        u8x8_cad_SendSequence(u8x8, u8x8_d_st75256_ryg24064_powersave0_seq);
      else
        u8x8_cad_SendSequence(u8x8, u8x8_d_st75256_ryg24064_powersave1_seq);

      break;
#ifdef U8X8_WITH_SET_CONTRAST
    case U8X8_MSG_DISPLAY_SET_CONTRAST:

      u8x8_cad_StartTransfer(u8x8);

      u8x8_cad_SendCmd(u8x8, 0x030 );
      u8x8_cad_SendCmd(u8x8, 0x081 );  /* there are 9 bit for the volume control */
      u8x8_cad_SendArg(u8x8, (arg_int & 0x1f)<<1 );	/* lower 6 bit */
      u8x8_cad_SendArg(u8x8, (arg_int>>5));		/* upper 3 bit */

      u8x8_cad_EndTransfer(u8x8);
      break;
#endif
    case U8X8_MSG_DISPLAY_DRAW_TILE:

      u8x8_cad_StartTransfer(u8x8);
      x = ((u8x8_tile_t *)arg_ptr)->x_pos;
      x *= 8;

      u8x8_cad_SendCmd(u8x8, 0x030 );	/* select command set */
      u8x8_cad_SendCmd(u8x8, 0x075 );	/* row */
      u8x8_cad_SendArg(u8x8, u8x8->x_offset + (((u8x8_tile_t *)arg_ptr)->y_pos));	/* x offset is used as y offset */
      u8x8_cad_SendArg(u8x8, 0x04f);
      //u8x8_cad_SendArg(u8x8, (((u8x8_tile_t *)arg_ptr)->y_pos));
      u8x8_cad_SendCmd(u8x8, 0x015 );	/* col */
      u8x8_cad_SendArg(u8x8, x);
      u8x8_cad_SendArg(u8x8, 255);
      u8x8_cad_SendCmd(u8x8, 0x05c );

      do
      {
        c = ((u8x8_tile_t *)arg_ptr)->cnt;
        ptr = ((u8x8_tile_t *)arg_ptr)->tile_ptr;
        /* SendData can not handle more than 255 bytes, treat c > 31 correctly  */
        if ( c > 31 )
        {
          u8x8_cad_SendData(u8x8, 248, ptr); 	/* 31*8=248 */
          ptr+=248;
          c -= 31;
        }

        u8x8_cad_SendData(u8x8, c*8, ptr);
        arg_int--;
      } while( arg_int > 0 );

      u8x8_cad_EndTransfer(u8x8);
      break;
    default:
      return 0;
  }
  return 1;
}


uint8_t u8x8_d_st75256_ryg24064(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr)
{
	if ( u8x8_d_st75256_ryg24064_generic(u8x8, msg, arg_int, arg_ptr) != 0 )
	    return 1;
	  if ( msg == U8X8_MSG_DISPLAY_SETUP_MEMORY )
	  {
	    //u8x8_SetI2CAddress(u8x8, 0x078);		/* lowest I2C adr of the ST75256 */
	    u8x8_d_helper_display_setup_memory(u8x8, &u8x8_st75256_ryg24064_display_info);
	    return 1;
	  }
	  else if ( msg == U8X8_MSG_DISPLAY_INIT )
	  {
	    u8x8_d_helper_display_init(u8x8);
	    u8x8_cad_SendSequence(u8x8, u8x8_d_st75256_ryg24064_init_seq);
	    return 1;
	  }
	  else if  ( msg == U8X8_MSG_DISPLAY_SET_FLIP_MODE )
	  {
	    if ( arg_int == 0 )
	    {
	      u8x8_cad_SendSequence(u8x8, u8x8_d_st75256_ryg24064_flip0_seq);
	      u8x8->x_offset = u8x8->display_info->default_x_offset;
	    }
	    else
	    {
	      u8x8_cad_SendSequence(u8x8, u8x8_d_st75256_ryg24064_flip1_seq);
	      u8x8->x_offset = u8x8->display_info->flipmode_x_offset;
	    }
	    return 1;
	  }
	  return 0;
}



/* st75256 f */
void u8g2_Setup_st75256_ryg24064_f(u8g2_t *u8g2, const u8g2_cb_t *rotation, u8x8_msg_cb byte_cb, u8x8_msg_cb gpio_and_delay_cb)
{
  uint8_t tile_buf_height;
  uint8_t *buf;
  u8g2_SetupDisplay(u8g2, u8x8_d_st75256_ryg24064, u8x8_cad_011, byte_cb, gpio_and_delay_cb);
  buf = u8g2_m_30_20_f(&tile_buf_height);
  u8g2_SetupBuffer(u8g2, buf, tile_buf_height, u8g2_ll_hvline_vertical_top_lsb, rotation);
}


uint8_t u8x8_stm32_gpio_and_delay(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr)
{
	/* STM32 supports HW SPI, Remove unused cases like U8X8_MSG_DELAY_XXX & U8X8_MSG_GPIO_XXX */
	switch(msg)
	{
	case U8X8_MSG_GPIO_AND_DELAY_INIT:
		/* Insert codes for initialization */
		break;
	case U8X8_MSG_DELAY_MILLI:
		/* ms Delay */
		HAL_Delay(arg_int);
		break;
	case U8X8_MSG_GPIO_CS:
		/* Insert codes for SS pin control */
		HAL_GPIO_WritePin(GPIOA, cs_Pin, arg_int);
//		HAL_Delay(1);
		break;
	case U8X8_MSG_GPIO_DC:
		/* Insert codes for DC pin control */
		HAL_GPIO_WritePin(GPIOA, a0_Pin, arg_int);
		break;
	case U8X8_MSG_GPIO_RESET:
		/* Insert codes for RST pin control */
		HAL_GPIO_WritePin(GPIOA, rst_Pin, arg_int);
		break;
	}
	return 1;
}


uint8_t u8x8_byte_stm32_hw_spi(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr)
{
	switch(msg) {
	case U8X8_MSG_BYTE_SEND:
		/* Insert codes to transmit data SPI_SR_BSY */
		while(!(SPI1->SR & SPI_SR_TXE)){};
		if(HAL_SPI_Transmit_DMA(&hspi1, arg_ptr, arg_int) != HAL_OK){
			  Error_Handler();
		}
		while (SPI1->SR & SPI_SR_BSY){};

		break;
	case U8X8_MSG_BYTE_INIT:
		/* Insert codes to begin SPI transmission */
		break;
	case U8X8_MSG_BYTE_SET_DC:

		/* Control DC pin, U8X8_MSG_GPIO_DC will be called */
		while(!(SPI1->SR & SPI_SR_TXE)){};
		while (SPI1->SR & SPI_SR_BSY){};
		u8x8_gpio_SetDC(u8x8, arg_int);

		break;
	case U8X8_MSG_BYTE_START_TRANSFER:
		/* Select slave, U8X8_MSG_GPIO_CS will be called */
		u8x8_gpio_SetCS(u8x8, u8x8->display_info->chip_enable_level);

		break;
	case U8X8_MSG_BYTE_END_TRANSFER:
		/* Insert codes to end SPI transmission */

		while(!(SPI1->SR & SPI_SR_TXE)){};
		while (SPI1->SR & SPI_SR_BSY){};
		u8x8_gpio_SetCS(u8x8, u8x8->display_info->chip_disable_level);
		break;
	default:
		return 0;
	}
	return 1;
}


/* USER CODE BEGIN ledDrawTask */
/**
  * @brief  Function implementing the led draw thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END ledDrawTask */
void StartledDrawTask(void const * argument)
{
	 u8g2_Setup_st75256_ryg24064_f(&u8g2, U8G2_R0, u8x8_byte_stm32_hw_spi, u8x8_stm32_gpio_and_delay);
	 u8g2_InitDisplay(&u8g2);
	 u8g2_SetPowerSave(&u8g2, 0);

//	 u8g2_ClearDisplay(&u8g2);
//	 u8g2_ClearBuffer(&u8g2);
//
//	  u8g2_SetFont(&u8g2, u8g2_font_cu12_t_cyrillic);
//	  u8g2_DrawUTF8(&u8g2,15,15, "Привет мир!");
//
//	   u8g2_SetFont(&u8g2, u8g2_font_ncenB08_tr);
//
//	   u8g2_DrawStr(&u8g2,30,30,"Hello World!");
//
////	   u8g2_DrawCircle(&u8g2, 45, 45, 10, U8G2_DRAW_ALL);
////	   u8g2_DrawTriangle(&u8g2, 200, 20, 220, 20, 210, 48);
////	   u8g2_DrawFrame(&u8g2, 140, 5, 50, 50);
////	   u8g2_DrawLine(&u8g2, 1,60, 230,60 );
//
//	   u8g2_SendBuffer(&u8g2);

	for(;;){

		 u8g2_ClearDisplay(&u8g2);
//		 u8g2_ClearBuffer(&u8g2);

		 HAL_Delay(999);

		 u8g2_SetFont(&u8g2, u8g2_font_cu12_t_cyrillic);
		 u8g2_DrawUTF8(&u8g2,15,15, "Привет мир!");

		 u8g2_SetFont(&u8g2, u8g2_font_ncenB08_tr);
		 u8g2_DrawStr(&u8g2,30,30,"Hello World!");

		 u8g2_SendBuffer(&u8g2);

		 HAL_Delay(999);
	}

}
