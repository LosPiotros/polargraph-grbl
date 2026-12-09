/*
  system.c - Handles system level commands and real-time processes
  Part of Grbl

  Copyright (c) 2014-2015 Sungeun K. Jeon  

  Grbl is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  Grbl is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with Grbl.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "grbl.h"


void system_init() 
{
  CONTROL_DDR &= ~(CONTROL_MASK); // Configure as input pins
  #ifdef DISABLE_CONTROL_PIN_PULL_UP
    CONTROL_PORT &= ~(CONTROL_MASK); // Normal low operation. Requires external pull-down.
  #else
    CONTROL_PORT |= CONTROL_MASK;   // Enable internal pull-up resistors. Normal high operation.
  #endif
#ifndef POLARGRAPH_NO_CONTROL_PINS
  CONTROL_PCMSK |= CONTROL_MASK;  // Enable specific pins of the Pin Change Interrupt
  PCICR |= (1 << CONTROL_INT);   // Enable Pin Change Interrupt
#endif
}


// Pin change interrupt for pin-out commands, i.e. cycle start, feed hold, and reset. Sets
// only the realtime command execute variable to have the main program execute these when 
// its ready. This works exactly like the character-based realtime commands when picked off
// directly from the incoming serial data stream.
#ifndef POLARGRAPH_NO_CONTROL_PINS
ISR(CONTROL_INT_vect) 
{
  uint8_t pin = (CONTROL_PIN & CONTROL_MASK);
  #ifndef INVERT_ALL_CONTROL_PINS
    pin ^= CONTROL_INVERT_MASK;
  #endif
  // Enter only if any CONTROL pin is detected as active.
  if (pin) { 
    if (bit_istrue(pin,bit(RESET_BIT))) {
      mc_reset();
    } else if (bit_istrue(pin,bit(CYCLE_START_BIT))) {
      bit_true(sys_rt_exec_state, EXEC_CYCLE_START);
    #ifndef ENABLE_SAFETY_DOOR_INPUT_PIN
      } else if (bit_istrue(pin,bit(FEED_HOLD_BIT))) {
        bit_true(sys_rt_exec_state, EXEC_FEED_HOLD); 
    #else
      } else if (bit_istrue(pin,bit(SAFETY_DOOR_BIT))) {
        bit_true(sys_rt_exec_state, EXEC_SAFETY_DOOR);
    #endif
    } 
  }
}
#endif


// Returns if safety door is ajar(T) or closed(F), based on pin state.
uint8_t system_check_safety_door_ajar()
{
  #ifdef ENABLE_SAFETY_DOOR_INPUT_PIN
    #ifdef INVERT_CONTROL_PIN
      return(bit_istrue(CONTROL_PIN,bit(SAFETY_DOOR_BIT)));
    #else
      return(bit_isfalse(CONTROL_PIN,bit(SAFETY_DOOR_BIT)));
    #endif
  #else
    return(false); // Input pin not enabled, so just return that it's closed.
  #endif
}


// Executes user startup script, if stored.
// Polargraph: true if a G-code line could move the machine (axis words, or G28/G30 which move
// to a stored point). Such lines are not allowed as startup lines: they would run after every reset.
static uint8_t line_has_motion(char *line)
{
  char *p = line;
  for (; *p; p++) {
    if (*p == 'X' || *p == 'Y' || *p == 'Z') { return(true); }
    if (*p == 'G' && p[1] == '3' && p[2] == '0') { return(true); }
    if (*p == 'G' && p[1] == '2' && p[2] == '8') { return(true); }
  }
  return(false);
}

void system_execute_startup(char *line) 
{
  uint8_t n;
  for (n=0; n < N_STARTUP_LINE; n++) {
    if (!(settings_read_startup_line(n, line))) {
      report_status_message(STATUS_SETTING_READ_FAIL);
    } else {
      if (line[0] != 0) {
        printString(line); // Echo startup line to indicate execution.
        if (line_has_motion(line)) { report_status_message(STATUS_INVALID_STATEMENT); continue; } // Polargraph
        report_status_message(gc_execute_line(line));
      }
    } 
  }  
}


// Directs and executes one line of formatted input from protocol_process. While mostly
// incoming streaming g-code blocks, this also executes Grbl internal commands, such as 
// settings, initiating the homing cycle, and toggling switch states. This differs from
// the realtime command module by being susceptible to when Grbl is ready to execute the 
// next line during a cycle, so for switches like block delete, the switch only effects
// the lines that are processed afterward, not necessarily real-time during a cycle, 
// since there are motions already stored in the buffer. However, this 'lag' should not
// be an issue, since these commands are not typically used during a cycle.
uint8_t system_execute_line(char *line) 
{   
  uint8_t char_counter = 1; 
  uint8_t helper_var = 0; // Helper variable
  float parameter, value;
  switch( line[char_counter] ) {
    case 0 : report_grbl_help(); break;
    case '$': case 'G': case 'C': case 'X':
      if ( line[(char_counter+1)] != 0 ) { return(STATUS_INVALID_STATEMENT); }
      switch( line[char_counter] ) {
        case '$' : // Prints Grbl settings
          if ( sys.state & (STATE_CYCLE | STATE_HOLD) ) { return(STATUS_IDLE_ERROR); } // Block during cycle. Takes too long to print.
          else { report_grbl_settings(); }
          break;
        case 'G' : // Prints gcode parser state
          // TODO: Move this to realtime commands for GUIs to request this data during suspend-state.
          report_gcode_modes();
          break;   
        case 'C' : // Set check g-code mode [IDLE/CHECK]
          // Perform reset when toggling off. Check g-code mode should only work if Grbl
          // is idle and ready, regardless of alarm locks. This is mainly to keep things
          // simple and consistent.
          if ( sys.state == STATE_CHECK_MODE ) { 
            mc_reset(); 
            report_feedback_message(MESSAGE_DISABLED);
          } else {
            if (sys.state) { return(STATUS_IDLE_ERROR); } // Requires no alarm mode.
            sys.state = STATE_CHECK_MODE;
            report_feedback_message(MESSAGE_ENABLED);
          }
          break; 
        case 'X' : // Disable alarm lock [ALARM]
          if (sys.state == STATE_ALARM) { 
            report_feedback_message(MESSAGE_ALARM_UNLOCK);
            sys.state = STATE_IDLE;
            // Don't run startup script. Prevents stored moves in startup from causing accidents.
            if (system_check_safety_door_ajar()) { // Check safety door switch before returning.
              bit_true(sys_rt_exec_state, EXEC_SAFETY_DOOR);
              protocol_execute_realtime(); // Enter safety door mode.
            }
          } // Otherwise, no effect.
          break;                   
    //  case 'J' : break;  // Jogging methods
          // TODO: Here jogging can be placed for execution as a seperate subprogram. It does not need to be 
          // susceptible to other realtime commands except for e-stop. The jogging function is intended to
          // be a basic toggle on/off with controlled acceleration and deceleration to prevent skipped 
          // steps. The user would supply the desired feedrate, axis to move, and direction. Toggle on would
          // start motion and toggle off would initiate a deceleration to stop. One could 'feather' the
          // motion by repeatedly toggling to slow the motion to the desired location. Location data would 
          // need to be updated real-time and supplied to the user through status queries.
          //   More controlled exact motions can be taken care of by inputting G0 or G1 commands, which are 
          // handled by the planner. It would be possible for the jog subprogram to insert blocks into the
          // block buffer without having the planner plan them. It would need to manage de/ac-celerations 
          // on its own carefully. This approach could be effective and possibly size/memory efficient.  
//       }
//       break;
      }
      break;
    default : 
      // Block any system command that requires the state as IDLE/ALARM. (i.e. EEPROM, homing)
      if ( !(sys.state == STATE_IDLE || sys.state == STATE_ALARM) ) { return(STATUS_IDLE_ERROR); }
      switch( line[char_counter] ) {
        case '#' : // Print Grbl NGC parameters
          if ( line[++char_counter] != 0 ) { return(STATUS_INVALID_STATEMENT); }
          else { report_ngc_parameters(); }
          break;          
        case 'H' : // Polargraph: "the gondola is at the home point now" [IDLE/ALARM]
          // No limit switches and no homing moves: the pen must already sit on the home mark
          // (X = $28/2, Y = $29). Nothing moves. Works with the CNCjs Home button. Clears an alarm.
          if ( line[++char_counter] != 0 ) { return(STATUS_INVALID_STATEMENT); }
          system_set_home();
          sys.state = STATE_IDLE;
          printPgmString(PSTR("[Home set]\r\n"));
          break;
        case 'I' : // Print or store build info. [IDLE/ALARM]
          if ( line[++char_counter] == 0 ) { 
            settings_read_build_info(line);
            report_build_info(line);
          } else { // Store startup line [IDLE/ALARM]
            if(line[char_counter++] != '=') { return(STATUS_INVALID_STATEMENT); }
            helper_var = char_counter; // Set helper variable as counter to start of user info line.
            do {
              line[char_counter-helper_var] = line[char_counter];
            } while (line[char_counter++] != 0);
            settings_store_build_info(line);
          }
          break; 
        case 'R' : // Restore defaults [IDLE/ALARM]
          if (line[++char_counter] != 'S') { return(STATUS_INVALID_STATEMENT); }
          if (line[++char_counter] != 'T') { return(STATUS_INVALID_STATEMENT); }
          if (line[++char_counter] != '=') { return(STATUS_INVALID_STATEMENT); }
          if (line[char_counter+2] != 0) { return(STATUS_INVALID_STATEMENT); }                        
          switch (line[++char_counter]) {
            case '$': settings_restore(SETTINGS_RESTORE_DEFAULTS); break;
            case '#': settings_restore(SETTINGS_RESTORE_PARAMETERS); break;
            case '*': settings_restore(SETTINGS_RESTORE_ALL); break;
            default: return(STATUS_INVALID_STATEMENT);
          }
          // Polargraph: $RST=$ and $RST=* also reset $28/$29/$100/$101, so the saved belt lengths may
          // no longer match the pen: lock until re-homed, same as changing those settings by hand.
          if (line[char_counter] != '#') { system_polar_cache_clear(); system_forget_position(); }
          report_feedback_message(MESSAGE_RESTORE_DEFAULTS);
          mc_reset(); // Force reset to ensure settings are initialized correctly.
          break;
        case 'L' : // Polargraph: belt lengths in mm at the current position [IDLE/ALARM]
          if ( line[++char_counter] != 0 ) { return(STATUS_INVALID_STATEMENT); }
          printPgmString(PSTR("[Belts L:"));
          printFloat_CoordValue(sys.position[X_AXIS]/settings.steps_per_mm[X_AXIS]);
          printPgmString(PSTR(" R:"));
          printFloat_CoordValue(sys.position[Y_AXIS]/settings.steps_per_mm[Y_AXIS]);
          printPgmString(PSTR(" mm]\r\n"));
          break;
        case 'P' : // Polargraph: new pen fitted, reset the pen odometer [IDLE/ALARM]
          if ( line[++char_counter] != 0 ) { return(STATUS_INVALID_STATEMENT); }
          system_odo_pen_reset();
          printPgmString(PSTR("[Pen distance reset]\r\n"));
          break;
        case 'N' : // Startup lines. [IDLE/ALARM]
          if ( line[++char_counter] == 0 ) { // Print startup lines
            for (helper_var=0; helper_var < N_STARTUP_LINE; helper_var++) {
              if (!(settings_read_startup_line(helper_var, line))) {
                report_status_message(STATUS_SETTING_READ_FAIL);
              } else {
                report_startup_line(helper_var,line);
              }
            }
            break;
          } else { // Store startup line [IDLE Only] Prevents motion during ALARM.
            if (sys.state != STATE_IDLE) { return(STATUS_IDLE_ERROR); } // Store only when idle.
            helper_var = true;  // Set helper_var to flag storing method. 
            // No break. Continues into default: to read remaining command characters.
          }
        default :  // Storing setting methods [IDLE/ALARM]
          if(!read_float(line, &char_counter, &parameter)) { return(STATUS_BAD_NUMBER_FORMAT); }
          if(line[char_counter++] != '=') { return(STATUS_INVALID_STATEMENT); }
          if (helper_var) { // Store startup line
            // Prepare sending gcode block to gcode parser by shifting all characters
            helper_var = char_counter; // Set helper variable as counter to start of gcode block
            do {
              line[char_counter-helper_var] = line[char_counter];
            } while (line[char_counter++] != 0);
            if (line_has_motion(line)) { return(STATUS_INVALID_STATEMENT); } // Polargraph: no moves at start-up
            // Execute gcode block to ensure block is valid.
            helper_var = gc_execute_line(line); // Set helper_var to returned status code.
            if (helper_var) { return(helper_var); }
            else { 
              helper_var = trunc(parameter); // Set helper_var to int value of parameter
              settings_store_startup_line(helper_var,line);
            }
          } else { // Store global setting.
            if(!read_float(line, &char_counter, &value)) { return(STATUS_BAD_NUMBER_FORMAT); }
            if((line[char_counter] != 0) || (parameter > 255)) { return(STATUS_INVALID_STATEMENT); }
            helper_var = settings_store_global_setting((uint8_t)parameter, value);
            // Polargraph: new geometry or steps/mm means the remembered belt lengths no longer match
            // the pen position. Recompute nothing silently: ask for the gondola to be re-homed.
            if (!helper_var && (parameter == 28 || parameter == 29 || parameter == 100 || parameter == 101)) {
              system_polar_cache_clear();
              system_forget_position();
              printPgmString(PSTR("[Geometry changed: park at home, send $H]\r\n"));
            }
            return(helper_var);
          }
      }    
  }
  return(STATUS_OK); // If '$' command makes it to here, then everything's ok.
}


// Polargraph geometry. u = horizontal distance from a pulley centre to the belt attachment point on the
// gondola (towards the other pulley), v = how far below the pulley centre it hangs. Returns the belt length
// from the point where the loose end leaves the pulley (outer side) to the attachment point, in mm.
// With POLAR_PULLEY_RADIUS_MM = 0 this is just the straight distance sqrt(u*u + v*v).
static float polar_belt_length(float u, float v)
{
  float d_sqr = u*u + v*v;
  if (POLAR_PULLEY_RADIUS_MM > 0.0) { // constant: the compiler removes this branch when the radius is 0
    float r = POLAR_PULLEY_RADIUS_MM;
    float t_sqr = d_sqr - r*r;
    if (t_sqr < 0.0) { t_sqr = 0.0; }
    float t = sqrt(t_sqr); // straight part of the belt, from the pulley tangent point to the gondola
    float theta = atan2(-v, u) + atan2(t, r); // angle of the tangent point on the pulley
    return(t + r*(M_PI - theta)); // straight part + belt wrapped around the pulley
  }
  return(sqrt(d_sqr));
}


// Polargraph: pen X/Y (mm) to belt lengths in whole motor steps. Z is not touched.
void system_xy_to_belt_steps(float *xy, int32_t *steps)
{
  float ax = xy[X_AXIS] - POLAR_ATTACH_SPACING_MM/2.0; // left belt attachment point
  float ay = xy[Y_AXIS] - POLAR_PEN_OFFSET_MM;
  float ur = settings.distance - (xy[X_AXIS] + POLAR_ATTACH_SPACING_MM/2.0); // right attachment from right pulley
  steps[X_AXIS] = lround(polar_belt_length(ax, ay)*settings.steps_per_mm[X_AXIS]);
  steps[Y_AXIS] = lround(polar_belt_length(ur, ay)*settings.steps_per_mm[Y_AXIS]);
}


// Polargraph: belt lengths in steps back to pen X/Y (mm). The last answer is kept, because a status
// report asks for X and then Y with the same belt lengths. Cleared when $28/$29/$100/$101 change.
static int32_t last_steps[2];
static float last_x, last_y;
static bool polar_have_last = false;
void system_polar_cache_clear() { polar_have_last = false; }


// Polargraph: true if the pen point is outside the drawing area: the rectangle, and (POLAR_TENSION_CHECK)
// the places where one belt would carry too little or too much of the gondola's weight. Static tension of
// each belt, with both belts meeting at the attachment points: T_left/W = xr*L_left / (yy*(xl+xr)).
uint8_t system_polar_outside_area(float x, float y)
{
  if (x < POLAR_AREA_X_MIN || x > POLAR_AREA_X_MAX || y < POLAR_AREA_Y_MIN || y > POLAR_AREA_Y_MAX) { return(true); }
  #if POLAR_TENSION_CHECK
    float xl = x - POLAR_ATTACH_SPACING_MM/2.0;                    // > 0: X margin is larger than half the spacing
    float xr = settings.distance - x - POLAR_ATTACH_SPACING_MM/2.0; // > 0
    float yy = y - POLAR_PEN_OFFSET_MM;                             // > 0: Y_MIN is larger than the pen offset
    float k = yy*(xl+xr);
    float t_left = xr*sqrt(xl*xl + yy*yy);
    float t_right = xl*sqrt(xr*xr + yy*yy);
    if (t_left < POLAR_MIN_TENSION*k || t_right < POLAR_MIN_TENSION*k ||
        t_left > POLAR_MAX_TENSION*k || t_right > POLAR_MAX_TENSION*k) { return(true); }
  #endif
  return(false);
}


// Polargraph: remember the belt lengths in EEPROM (free area between the G28/G30 data and the
// startup lines), so a reset or power cycle does not have to assume the pen is at home.
// A state byte says whether the gondola has moved since the last save. It is set to "moved" before the
// first move after a save, and back to "saved" only after a complete save, so a reset or power cut at
// any moment (mid-move, during a feed hold, before the save, or half-way through it) is caught.
#define EEPROM_ADDR_POS_STATE 699U
#define EEPROM_ADDR_POSITION  700U // 8 bytes + check byte
#define EEPROM_ADDR_ODOMETER  712U // 8 bytes + check byte
#define POS_STATE_SAVED 0x5A
#define POS_STATE_MOVED 0xD1       // anything else (0xFF on a new chip) = never saved
#define POS_SAVE_POLLS 4           // idle '?' polls (CNCjs: 4 per second) before saving
#define EEPROM_ADDR_POS_WORN  698U // POS_WORN_MARK here: a state byte write did not stick
#define POS_WORN_MARK 0x3C

// Own check byte (grbl 0.9j's EEPROM checksum uses || by mistake and checks almost nothing).
uint8_t polar_check(uint8_t *p, uint8_t n)
{
  uint8_t c = 0xA7;
  while (n--) { c = ((c << 1) | (c >> 7)) + *p++; }
  return(c);
}
static void polar_eeprom_write(unsigned int addr, void *data, uint8_t n)
{
  uint8_t *p = (uint8_t*)data; uint8_t i;
  for (i=0; i<n; i++) { eeprom_put_char(addr+i, p[i]); }
  eeprom_put_char(addr+n, polar_check(p, n));
}
static uint8_t polar_eeprom_read(unsigned int addr, void *data, uint8_t n)
{
  uint8_t *p = (uint8_t*)data; uint8_t i;
  for (i=0; i<n; i++) { p[i] = eeprom_get_char(addr+i); }
  return(eeprom_get_char(addr+n) == polar_check(p, n));
}

// Polargraph pen odometer: whole mm drawn with G1, [0] = since $P (this pen), [1] = lifetime.
uint32_t odo_mm[2];
float odo_unsaved = 0.0; // mm drawn since the last save (added in the planner)
static void odo_save()
{
  uint32_t add = (uint32_t)odo_unsaved;
  odo_unsaved -= add;
  odo_mm[0] += add; odo_mm[1] += add;
  polar_eeprom_write(EEPROM_ADDR_ODOMETER, odo_mm, sizeof(odo_mm));
}
void system_odo_init()
{
  if (!polar_eeprom_read(EEPROM_ADDR_ODOMETER, odo_mm, sizeof(odo_mm))) { odo_mm[0] = odo_mm[1] = 0; }
}
void system_odo_pen_reset()
{
  odo_save(); odo_mm[0] = 0;
  polar_eeprom_write(EEPROM_ADDR_ODOMETER, odo_mm, sizeof(odo_mm));
}
static int32_t saved_pos[2];
static uint8_t idle_polls = 0;
static uint8_t pos_saved = false; // EEPROM state byte is POS_STATE_SAVED

// Write the state byte and read it back. A worn EEPROM cell that no longer takes "moved" would make a
// power cut restore an old position without warning, so a failed write switches the restore off for good.
static void pos_state_put(uint8_t v)
{
  eeprom_put_char(EEPROM_ADDR_POS_STATE, v);
  if (eeprom_get_char(EEPROM_ADDR_POS_STATE) != v && eeprom_get_char(EEPROM_ADDR_POS_WORN) != POS_WORN_MARK) {
    eeprom_put_char(EEPROM_ADDR_POS_WORN, POS_WORN_MARK);
    printPgmString(PSTR("[EEPROM worn: position restore is off until a $H save works]\r\n"));
  }
}

void system_save_position()
{
  odo_save();
  saved_pos[0] = sys.position[X_AXIS]; saved_pos[1] = sys.position[Y_AXIS];
  polar_eeprom_write(EEPROM_ADDR_POSITION, saved_pos, sizeof(saved_pos));
  pos_state_put(POS_STATE_SAVED); // last: only a complete save counts
  pos_saved = true;
}

// Called by the planner for every new move: the first one after a save marks the position as moving.
void system_position_moving()
{
  idle_polls = 0; // a save needs a full idle second after the last queued move
  if (pos_saved) { pos_saved = false; pos_state_put(POS_STATE_MOVED); }
}

// $28/$29/$100/$101 changed: the saved belt lengths no longer mean the same pen position.
// Lock (ALARM) until the gondola is parked at home and $H is sent ($X also unlocks).
void system_forget_position()
{
  saved_pos[0] = saved_pos[1] = 0x7FFFFFFF; // differs from any real position, so an idle poll after $X saves
  pos_saved = true; system_position_moving();
  sys.state = STATE_ALARM;
}

// Called on every '?' status request.
void system_position_poll()
{
  static uint8_t ram_warned = false; // Polargraph: one warning if the stack ever came close to the data
  if (!ram_warned && system_ram_never_used() < 32) {
    ram_warned = true;
    printPgmString(PSTR("[Warning: RAM almost full. Please send $I to author]\r\n"));
  }
  // grbl 0.9j stays "Idle" while a short command is queued but not started yet: never save then.
  if (sys.state != STATE_IDLE || plan_get_current_block() != NULL) { idle_polls = 0; return; }
  if (pos_saved && saved_pos[0] == sys.position[X_AXIS] && saved_pos[1] == sys.position[Y_AXIS] && odo_unsaved < 1.0) { return; }
  if (++idle_polls >= POS_SAVE_POLLS) { idle_polls = 0; system_save_position(); }
}

// Sync planner and parser to sys.position (belt lengths in steps).
static void polar_sync()
{
  system_polar_cache_clear();
  plan_sync_position();
  gc_sync_position();
}

// At start-up. Returns POS_RESTORED, POS_UNKNOWN (moved since the last save, reset while moving, or a
// damaged state byte or position: pen assumed at home, ALARM), POS_WORN (EEPROM worn: ALARM on every
// start) or POS_NEW (nothing saved yet: pen assumed at home, as in the original).
uint8_t system_restore_position()
{
  uint8_t state = eeprom_get_char(EEPROM_ADDR_POS_STATE);
  uint8_t pos_ok = polar_eeprom_read(EEPROM_ADDR_POSITION, saved_pos, sizeof(saved_pos));
  uint8_t result = POS_UNKNOWN;
  if (eeprom_get_char(EEPROM_ADDR_POS_WORN) == POS_WORN_MARK) { result = POS_WORN; }
  // Only a never-written chip (state 0xFF, no valid position) may assume home without a warning.
  uint8_t good = (state == POS_STATE_SAVED && pos_ok);
  uint8_t fresh = (state == 0xFF && !pos_ok);
  if (result == POS_WORN || diag_was_moving_reset() || !(good || fresh)) {
    system_set_home_no_save();
    saved_pos[0] = saved_pos[1] = 0x7FFFFFFF;
    return(result); // the state byte is not "saved", so further resets keep the lock
  }
  if (good) {
    sys.position[X_AXIS] = saved_pos[0]; sys.position[Y_AXIS] = saved_pos[1];
    polar_sync();
    pos_saved = true;
    return(POS_RESTORED);
  }
  system_set_home();
  return(POS_NEW);
}


// Polargraph: declare that the pen is at the home point (X = $28/2, Y = $29) and sync everything to it.
void system_set_home_no_save()
{
  float home[N_AXIS] = { settings.distance/2, settings.homing_vertical_distance, 0.0 };
  system_xy_to_belt_steps(home, sys.position); // sys.position holds belt lengths in steps; Z is kept
  polar_sync();
}
void system_set_home()
{
  system_set_home_no_save();
  // $H retries a worn EEPROM: clear the mark; the save below sets it again if the write still fails.
  if (eeprom_get_char(EEPROM_ADDR_POS_WORN) == POS_WORN_MARK) { eeprom_put_char(EEPROM_ADDR_POS_WORN, 0xFF); }
  system_save_position();
}


// ---- Polargraph crash diagnostics ----
// .noinit RAM is not cleared at start-up. After a reset (USB/DTR, button, brown-out, Ctrl-X does NOT
// count: that is a soft reset) it still holds what we wrote; after power-up it holds random bits.
#define DIAG_MAGIC  0xB01Du
static uint16_t diag_magic  __attribute__((section(".noinit")));
uint16_t diag_moving        __attribute__((section(".noinit")));
static uint16_t diag_was_moving __attribute__((section(".noinit"))); // copy taken before stepper_init clears it

// Runs before RAM is set up. The Uno's Optiboot clears MCUSR, so usually only the .noinit check below
// can tell power-up from reset. (r2 is not used: old Optiboot leaves junk there, which gave false "brown-out".)
void system_diag_capture(void) __attribute__((naked, used, section(".init3")));
void system_diag_capture(void)
{
  MCUSR = 0;
  diag_was_moving = diag_moving;
}

uint8_t diag_was_moving_reset() { return(diag_magic == DIAG_MAGIC && diag_was_moving == DIAG_MOVING_FLAG); }

// Fill unused RAM with a pattern, so $I can later tell how deep the stack has ever reached.
extern uint8_t __heap_start;
#define STACK_PAINT 0xC5
void system_diag_init()
{
  uint8_t *p = &__heap_start;
  uint8_t *sp = (uint8_t *)SP;
  while (p < sp - 8) { *p++ = STACK_PAINT; }
}

// Bytes of RAM the stack has never touched since power-up/reset.
uint16_t system_ram_never_used()
{
  uint8_t *p = &__heap_start;
  while (*p == STACK_PAINT && p <= (uint8_t *)RAMEND) { p++; }
  return(p - &__heap_start);
}

// Printed once after the start-up banner: reset-while-moving lock, or position restored.
uint8_t position_restored = POS_NEW;
void system_diag_report()
{
  if (settings_problem) {
    printPgmString(PSTR("[Settings look wrong: compare $$ with your notes, fix, then $1=255 and $X]\r\n"));
    sys.state = STATE_ALARM;
  }
  if (position_restored == POS_WORN) {
    printPgmString(PSTR("[EEPROM worn: position not saved. Park at home, send $H]\r\n"));
    sys.state = STATE_ALARM;
  } else if (position_restored == POS_UNKNOWN) {
    printPgmString(PSTR("[Position lost (reset or power-off while moving): park at home, send $H]\r\n"));
    sys.state = STATE_ALARM; // Polargraph: lock until $H or $X, so nothing draws from a wrong position
  } else if (position_restored == POS_RESTORED) {
    // After power-off (no magic in RAM) the drivers start at their own step 0, so the motors may have
    // jumped up to 2 full steps each; a warm reset (USB/DTR) keeps them powered and exact.
    if (diag_magic != DIAG_MAGIC) {
      printPgmString(PSTR("[Position restored after power-off: up to 2 mm off. Exact: park at home, $H]\r\n"));
    } else {
      printPgmString(PSTR("[Position restored, not assumed home]\r\n"));
    }
  }
  diag_magic = DIAG_MAGIC;
}
static void polar_belt_steps_to_xy(int32_t *steps, float *x_out, float *y_out)
{
  if (polar_have_last && last_steps[0] == steps[X_AXIS] && last_steps[1] == steps[Y_AXIS]) {
    *x_out = last_x; *y_out = last_y; return;
  }
  float a = steps[X_AXIS]/settings.steps_per_mm[X_AXIS];
  float b = steps[Y_AXIS]/settings.steps_per_mm[Y_AXIS];
  float g = POLAR_ATTACH_SPACING_MM;
  float d = settings.distance - g; // distance between the two attachment points' pulley-side positions
  // Straight-line first guess (exact when pulley radius is 0).
  float ax = (a*a - b*b + d*d)/(2.0*d);
  float ay_sqr = a*a - ax*ax;
  float ay = (ay_sqr > 0.0) ? sqrt(ay_sqr) : 0.0;
  if (POLAR_PULLEY_RADIUS_MM > 0.0) {
    // The pulley wrap changes the belt length slightly. Correct the guess a few times, using the
    // straight-line geometry to turn the length error into a position error.
    uint8_t n;
    for (n=0; n<3; n++) {
      float ur = settings.distance - (ax + g);
      float ls = sqrt(ax*ax + ay*ay);
      float rs = sqrt(ur*ur + ay*ay);
      if (ls < 1.0 || rs < 1.0) { break; }
      float e_l = a - polar_belt_length(ax, ay);
      float e_r = b - polar_belt_length(ur, ay);
      float j11 = ax/ls;  float j12 = ay/ls;
      float j21 = -ur/rs; float j22 = ay/rs;
      float det = j11*j22 - j12*j21;
      if (fabs(det) < 0.0001) { break; }
      ax += (e_l*j22 - j12*e_r)/det;
      ay += (j11*e_r - j21*e_l)/det;
    }
  }
  last_steps[0] = steps[X_AXIS]; last_steps[1] = steps[Y_AXIS];
  last_x = ax + g/2.0;
  last_y = ay + POLAR_PEN_OFFSET_MM;
  polar_have_last = true;
  *x_out = last_x; *y_out = last_y;
}


// Returns machine position of axis 'idx'. Must be sent a 'step' array.
// Polargraph: the step array holds belt lengths (X = left motor, Y = right motor),
// so both are needed to find either Cartesian coordinate.
float system_convert_axis_steps_to_mpos(int32_t *steps, uint8_t idx)
{
  if (idx == Z_AXIS) { return(steps[idx]/settings.steps_per_mm[idx]); }
  float x, y;
  polar_belt_steps_to_xy(steps, &x, &y);
  if (idx == X_AXIS) { return(x); }
  return(y);
}


void system_convert_array_steps_to_mpos(float *position, int32_t *steps)
{
  uint8_t idx;
  for (idx=0; idx<N_AXIS; idx++) {
    position[idx] = system_convert_axis_steps_to_mpos(steps, idx);
  }
  return;
}


// CoreXY calculation only. Returns x or y-axis "steps" based on CoreXY motor steps.
#ifdef COREXY
  int32_t system_convert_corexy_to_x_axis_steps(int32_t *steps)
  {
    return( (steps[A_MOTOR] + steps[B_MOTOR])/2 );
  }
  int32_t system_convert_corexy_to_y_axis_steps(int32_t *steps)
  {
    return( (steps[A_MOTOR] - steps[B_MOTOR])/2 );
  }
#endif

