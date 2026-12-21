/**
  ******************************************************************************
  * @file    app_ui.h
  * @brief   Two page user interface: a live temperature and humidity page and
  *          an about page with the student information.
  ******************************************************************************
  */
#ifndef __APP_UI_H
#define __APP_UI_H

#include "stm32f10x.h"

/**
  * @brief  Run the interface, it never returns.
  * @param  lcd_id : value read from the panel identification register
  */
void App_Run(uint16_t lcd_id);

#endif /* __APP_UI_H */
