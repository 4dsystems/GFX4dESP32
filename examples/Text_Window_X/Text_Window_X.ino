//
// NB! This is a file generated from the .4Dino file, changes will be lost
//     the next time the .4Dino file is built
//
#include "gfx4desp32_gen4_ESP32_70CT_CLB.h"

gfx4desp32_gen4_ESP32_70CT_CLB gfx = gfx4desp32_gen4_ESP32_70CT_CLB();

#include "Text_Window_XConst.h"    // Note. This file will not be created if there are no generated graphics
#include "TextWindowX.h"
// Uncomment if using GC* in program flash.
#include "Text_Window_XGCx.h"     // Note. This file will be generated when graphics destination program flash

/****************************************************************************************************************
* TextWindowX example                                                                                           *
* This example demonstrates how to use the Text Window X addition to gfx4desp32. Text Window X allows multiple  *
* windows, Inherent flash based fonts. Flashing cursor is used as an input window. Simple editing and           *
* transparent window over a background. seperate KeyIn and print write methods. Storage for the Text Window is  *
* PSRAM.                                                                                                        *
****************************************************************************************************************/

// 1. Declare text windows with PSRAM storage size
TextWindowX termX(&gfx, 4096);
TextWindowX TW2(&gfx, 4096);

int output = 0;

void setup()
{
  gfx.begin();
  gfx.ScrollEnable(false);
  gfx.BacklightOn(true);
  gfx.Orientation(LANDSCAPE);
  gfx.SmoothScrollSpeed(5);
  gfx.Cls(RED);
  gfx.BacklightOn(true);
  gfx.TextColor(WHITE, BLACK);
  gfx.Font(2);
  gfx.Open4dGFX(Text_Window_X, Text_Window_X_size); // Opens GCJ from program space using array name and size
  gfx.TextSize(1);
  gfx.touch_Set(TOUCH_ENABLE);

  // 2. Create TextWindowX's
  termX.create(10, 10, 280, 240, BLACK, WHITE, BLACK);
  termX.setCursorEnabled(true);
  TW2.create(510, 10, 280, 240, BLACK, WHITE, BLACK);

  // 3. Print mixed fonts inside the same TextWindowX
  termX.setFont(2);  // System font 2
  termX.setTextColor(YELLOW);
  termX.println("=== TextWindowX Terminal ===");
  TW2.setFont(2);
  TW2.println("== This is second Window TW2 ==");

  // Example using a proportional custom font (uncomment when IFont1 is included)
  termX.setFont(IFont1, true);
  termX.setTextColor(WHITE);
  termX.println("Supports variable-width fonts,");
  termX.println("backspace erase, and CR commands.");
  termX.println();

  // 4. Demonstrate pixel-accurate backspace across variable-width characters
  termX.setTextColor(LIGHTGREEN);
  termX.print("Typing typo: WiFi_123");
  delay(800);
  termX.print("\b\b\bOK!");  // Erases '1', '2', '3' using exact glyph widths and prints 'OK!'
  termX.println();

  // 5. Demonstrate that the original built-in TextWindow remains completely independent
  gfx.TextWindow(300, 10, 200, 240, NAVY, WHITE, SILVER);
  gfx.TWprintln("Original TextWindow");
  gfx.TWprintln("Unaffected by"); gfx.TWprintln("TextWindowX");
  gfx.TWprintln("Commands:");
  gfx.TWprintln("font1");
  gfx.TWprintln("font2");
  gfx.TWprintln("textwindow");
  gfx.TWprintln("tw2");
  gfx.TWprintln("clear");
  gfx.TWprintln("restore");

  // Prompt for serial/keyboard input in TextWindowX
  termX.setTextColor(CYAN);
  termX.print("> ");

  gfx.imageTouchEnableRange(iKeyboard1_0, iKeyboard1_59, true, KEYPAD) ;   // init_Keyboard1 enable touch on keys (on Form1)
  gfx.imageTouchEnable(iKeyboard1, false) ;                  // init_Keyboard1 disable touch on full keyboard (on Form1)
  gfx.UserImages(iKeyboard1,0) ;                             // init_Keyboard1 show initially, if required (on Form1)
#ifndef IFont1_size                                          // init_IFont1 Will not be defined if FontLocation is uSD
  IFont1 = gfx.Open4dFont("Text_Window_X.IFont1");           // init_IFont1
  if (!IFont1)                                               // init_IFont1
  {                                                          // init_IFont1
    gfx.println("Failed opening IFont1");                    // init_IFont1
    while(true);                                             // init_IFont1
  }                                                          // init_IFont1
#endif                                                       // init_IFont1 end if FontLocation is uSD
} // end Setup **do not alter, remove or duplicate this line**

void loop()
{
  // put your main code here, to run repeatedly:
  int itouched, val ;
  if(gfx.touch_Update())
  {
    itouched = gfx.imageTouched() ;
    switch (itouched)
    {                                                         // start touched selection **do not alter, remove or duplicate this line**
      // case statements for Knobs and Sliders go here
      default :                                               // end touched selection **do not alter, remove or duplicate this line**
        int button = gfx.ImageTouchedAuto();    // use default for keyboards and buttons
        val = gfx.getImageValue(button);
        switch (button)
        {                                                     // start button selection **do not alter, remove or duplicate this line**
          // case, one for each button or keyboard, default should end up as -1
          case iKeyboard1_0 ... iKeyboard1_59 :                                      // process_Keyboard1 process Keyboard (on Form1)
            int key = gfx.DecodeKeypad(iKeyboard1, button, iKeyboard1keystrokes, oKeyboard1);
            if(key == 28) key = 130;
            if(key == 29) key = 131;
            if(key == 30) key = 128;
            if(key == 31) key = 129;
            termX.keyIn((uint8_t)key);
            // process key pressed
            break ;
        }                                                     // end button selection **do not alter, remove or duplicate this line**
    }
    int p = gfx.touch_GetPen();
    if (p == TOUCH_PRESSED){
      int x = gfx.touch_GetX();
      int y = gfx.touch_GetY();
      if (x > 512 && x < 786 && y > 13 && y < 247){
        gfx.CircleFilledAA(x, y, 1.5, BLUE);
      }
    }
  }

  // Forward characters typed in Serial Monitor into TextWindowX
  termX.updateCursor();
  TW2.updateCursor();

    if (termX.commandAvailable()) {
        String cmd = termX.readCommand();
        cmd.trim();
      if (output == 0){
        TW2.setTextColor(ORANGE);
        TW2.print("Executed: ");
        TW2.println(cmd);
      } else {
        gfx.TWtextcolor(ORANGE);
        gfx.TWprint("Executed: ");
        gfx.TWprintln(cmd);
      }
        // Built-in demo commands
        if (cmd.equalsIgnoreCase("clear")) {
            TW2.clear();
        } else if (cmd.equalsIgnoreCase("restore")) {
            // Wipes the window and redraws every recorded glyph with its original font & color
            TW2.restore();
        } else if (cmd.equalsIgnoreCase("font1")) {
            TW2.setFont(1);
            TW2.println("Switched to System Font 1");
        } else if (cmd.equalsIgnoreCase("font2")) {
            TW2.setFont(2);
            TW2.println("Switched to System Font 2");
        } else if (cmd.equalsIgnoreCase("tw2")) {
            output = 0;
            TW2.println("Output to TW2");
        } else if (cmd.equalsIgnoreCase("textwindow")) {
            output = 1;
            gfx.TWprintln("Output to TextWindow");
         }
        // Reprint prompt
        termX.setTextColor(CYAN);
        termX.print("> ");
    }

}

