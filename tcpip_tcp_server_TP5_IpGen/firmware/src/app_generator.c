/*******************************************************************************
  MPLAB Harmony Application Source File
  
  Company:
    Microchip Technology Inc.
  
  File Name:
    app_generator.c

  Summary:
    This file contains the source code for the MPLAB Harmony application.

  Description:
    This file contains the source code for the MPLAB Harmony application.  It 
    implements the logic of the application's state machine and it may call 
    API routines of other MPLAB Harmony modules in the system, such as drivers,
    system services, and middleware.  However, it does not call any of the
    system interfaces (such as the "Initialize" and "Tasks" functions) of any of
    the modules in the system or make any assumptions about when those functions
    are called.  That is the responsibility of the configuration-specific system
    files.
 *******************************************************************************/

// DOM-IGNORE-BEGIN
/*******************************************************************************
Copyright (c) 2013-2014 released Microchip Technology Inc.  All rights reserved.

Microchip licenses to you the right to use, modify, copy and distribute
Software only when embedded on a Microchip microcontroller or digital signal
controller that is integrated into your product or third party product
(pursuant to the sublicense terms in the accompanying license agreement).

You should refer to the license agreement accompanying this Software for
additional information regarding your rights and obligations.

SOFTWARE AND DOCUMENTATION ARE PROVIDED "AS IS" WITHOUT WARRANTY OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING WITHOUT LIMITATION, ANY WARRANTY OF
MERCHANTABILITY, TITLE, NON-INFRINGEMENT AND FITNESS FOR A PARTICULAR PURPOSE.
IN NO EVENT SHALL MICROCHIP OR ITS LICENSORS BE LIABLE OR OBLIGATED UNDER
CONTRACT, NEGLIGENCE, STRICT LIABILITY, CONTRIBUTION, BREACH OF WARRANTY, OR
OTHER LEGAL EQUITABLE THEORY ANY DIRECT OR INDIRECT DAMAGES OR EXPENSES
INCLUDING BUT NOT LIMITED TO ANY INCIDENTAL, SPECIAL, INDIRECT, PUNITIVE OR
CONSEQUENTIAL DAMAGES, LOST PROFITS OR LOST DATA, COST OF PROCUREMENT OF
SUBSTITUTE GOODS, TECHNOLOGY, SERVICES, OR ANY CLAIMS BY THIRD PARTIES
(INCLUDING BUT NOT LIMITED TO ANY DEFENSE THEREOF), OR OTHER SIMILAR COSTS.
 *******************************************************************************/
// DOM-IGNORE-END


// *****************************************************************************
// *****************************************************************************
// Section: Included Files 
// *****************************************************************************
// *****************************************************************************


#include "driver/tmr/drv_tmr_static.h" //driver timer static 
#include "app_generator.h"
#include "Mc32gestSpiDac.h"
#include "MenuGen.h"
#include "GesPec12.h"
#include "Generateur.h"
#include "GesS9.h"
#include "Mc32DriverLcd.h"
#include "Mc32gest_SerComm.h"
#include "Mc32gestI2cSeeprom.h"
//#include "bsp.h"
// *****************************************************************************
// *****************************************************************************
// Section: Global Data Definitions
// *****************************************************************************
// *****************************************************************************

// *****************************************************************************
/* Application Data

  Summary:
    Holds application data

  Description:
    This structure holds the application's data.

  Remarks:
    This structure should be initialized by the APP_Initialize function.
    
    Application strings and buffers are be defined outside this structure.
*/

APP_GENERATOR_DATA app_generatorData;
extern bool etatIP;
extern APP_DATA appData;
S_ParamGen LocalParamGen;
S_ParamGen RemoteParamGen;
// *****************************************************************************
// *****************************************************************************
// Section: Application Callback Functions
// *****************************************************************************
// *****************************************************************************

/* TODO:  Add any necessary callback functions.
*/

// *****************************************************************************
// *****************************************************************************
// Section: Application Local Functions
// *****************************************************************************
// *****************************************************************************


/* TODO:  Add any necessary local functions.
*/


// *****************************************************************************
// *****************************************************************************
// Section: Application Initialization and State Machine Functions
// *****************************************************************************
// *****************************************************************************

/*******************************************************************************
  Function:
    void APP_GENERATOR_Initialize ( void )

  Remarks:
    See prototype in app_generator.h.
 */

void APP_GENERATOR_Initialize ( void )
{
    /* Place the App state machine in its initial state. */
    app_generatorData.state = APP_GENERATOR_STATE_INIT;

    
    /* TODO: Initialize your application's state machine and other
     * parameters.
     */
}


/******************************************************************************
  Function:
    void APP_GENERATOR_Tasks ( void )

  Remarks:
    See prototype in app_generator.h.
 */
uint8_t ipAddrs[4] ;
void APP_GENERATOR_Tasks ( void )
{
     static bool changementEtat = false;
     
     static uint16_t wait_time = 0; 
    /* Check the application's current state. */
    switch ( app_generatorData.state )
    {
        /* Application's initial state. */
        case APP_GENERATOR_STATE_INIT:
        {
            bool appInitialized = true;
            // ajout init drivers timers statiques 
            DRV_TMR0_Initialize(); 
            DRV_TMR1_Initialize(); 
            lcd_init();
            lcd_bl_on();
                        // Initialisation PEC12 et du bouton S9
            Pec12Init();
            S9Init();
            I2C_InitMCP79411();
            // Initialisation du generateur
            GENSIG_Initialize(&LocalParamGen);
            // Init SPI DAC
            SPI_InitLTC2604();
             // Active les timers 
            DRV_TMR0_Start();
            DRV_TMR1_Start();
            GENSIG_UpdateSignal(&LocalParamGen);
            GENSIG_UpdatePeriode(&LocalParamGen);
            //affichage des informations relative au TP
            lcd_gotoxy(1,1);
            printf_lcd("TP5 gen ip 2026");
            lcd_gotoxy(1,2);
            printf_lcd("Schafroth");
            lcd_gotoxy(1,3);
            printf_lcd("Mlynek");
            RemoteParamGen = LocalParamGen;
            app_generatorData.state = APP_GENERATOR_STATE_WAIT;
            break;

        }

         case APP_GENERATOR_STATE_WAIT :
          // nothing to do
        break;
        
        case APP_GENERATOR_STATE_SERVICE_TASKS:
        {
            if(app_generatorData.newIp)
            {
                wait_time++;

                lcd_gotoxy(7,2);
                printf_lcd("Adr. IP");

                lcd_gotoxy(1,3);
                lcd_put_string_ram(app_generatorData.str);

                lcd_bl_on();

                if(wait_time >= MAX_WAIT_TIME)
                {
                    app_generatorData.newIp = false;
                    //etatIP = true;
                    wait_time = 0;

                    // Forcer le réaffichage du menu
                    changementEtat = true;
                }
            }
            else
            {
                BSP_LEDToggle(BSP_LED_2);

                // MODE DISTANT
                if(etatIP)
                {
                    lcd_bl_on();

                    if(changementEtat == true)
                    {
                        MENU_Initialize(&RemoteParamGen);
                        changementEtat = false;
                    }

                    GENSIG_UpdateSignal(&RemoteParamGen);
                    GENSIG_UpdatePeriode(&RemoteParamGen);

                    if(ipSave == true)
                    {
                        MENU_DemandeSave();
                    }
                    else
                    {
                        MENU_Execute(&RemoteParamGen, true);
                    }
                }
                // MODE LOCAL
                else
                {
                    if(changementEtat == true)
                    {
                        MENU_Initialize(&LocalParamGen);
                        changementEtat = false;
                    }

                    MENU_Execute(&LocalParamGen, false);

                    GENSIG_UpdateSignal(&LocalParamGen);
                    GENSIG_UpdatePeriode(&LocalParamGen);
                }
            }

            APP_UpdateGeneratorState(APP_GENERATOR_STATE_WAIT);
            break;
        }

        /* TODO: implement your application state machine.*/
        

        /* The default state should never be executed. */
        default:
        {
            /* TODO: Handle error in application's state machine. */
            break;
        }
    }
}

 void APP_UpdateGeneratorState ( APP_GENERATOR_STATES NewState )
{
    app_generatorData.state = NewState;
}
 
void APPGEN_DispNewAddress (IPV4_ADDR ipAddr)
{
    app_generatorData.newIp = true;
    uint8_t Clear_Index;
    
    // je ne me rappel plus de comment faire le clear lcd donc voici le maxi lcd clear
    for(Clear_Index = 1; Clear_Index <= 4; Clear_Index++)  
        {
            lcd_ClearLine(Clear_Index);
        }
    {
        // Formate l'adresse IP en string 
        sprintf(app_generatorData.str, "IP : %d.%d.%d.%d", ipAddr.v[0], ipAddr.v[1], ipAddr.v[2], ipAddr.v[3]); 
    }
}
/*******************************************************************************
 End of File
 */
