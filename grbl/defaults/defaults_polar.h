/*
  defaults_polar.h - defaults settings configuration file
  Part of Grbl

  Copyright (c) 2012-2015 Sungeun K. Jeon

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

/* The defaults.h file serves as a central default settings file for different machine
   types, from DIY CNC mills to CNC conversions of off-the-shelf machines. The settings
   here are supplied by users, so your results may vary. However, this should give you
   a good starting point as you get to know your machine and tweak the settings for your
   nefarious needs. */

#ifndef defaults_h
#define defaults_h

  // Polargraph defaults = the live $$ read from the machine on 2026-12-05 (TMC2209 at 1/16, GT2 20T).
  // These are only used after $RST=$, $RST=* or a fresh/corrupt EEPROM, so they must match the machine.
  #define DEFAULT_X_STEPS_PER_MM 80.0    // $100 = 200 steps x 16 microsteps / 40 mm per turn
  #define DEFAULT_Y_STEPS_PER_MM 80.0    // $101
  #define DEFAULT_Z_STEPS_PER_MM 250.0   // $102
  #define DEFAULT_X_MAX_RATE 1200.0      // $110 mm/min
  #define DEFAULT_Y_MAX_RATE 1200.0      // $111
  #define DEFAULT_Z_MAX_RATE 120.0       // $112
  #define DEFAULT_X_ACCELERATION (100.0*60*60) // $120 = 100 mm/s^2
  #define DEFAULT_Y_ACCELERATION (100.0*60*60) // $121
  #define DEFAULT_Z_ACCELERATION (10.0*60*60)  // $122
  #define DEFAULT_X_MAX_TRAVEL 2000.0    // $130
  #define DEFAULT_Y_MAX_TRAVEL 2000.0    // $131
  #define DEFAULT_Z_MAX_TRAVEL 200.0     // $132
  #define DEFAULT_STEP_PULSE_MICROSECONDS 10 // $0
  #define DEFAULT_STEPPING_INVERT_MASK 0 // $2
  #define DEFAULT_DIRECTION_INVERT_MASK 0 // $3 (was 3 before the TMC2209 swap)
  #define DEFAULT_STEPPER_IDLE_LOCK_TIME 255 // $1 = motors always on, so the gondola cannot drop
  #define DEFAULT_STATUS_REPORT_MASK ((BITFLAG_RT_STATUS_MACHINE_POSITION)|(BITFLAG_RT_STATUS_WORK_POSITION)) // $10=3
  #define DEFAULT_JUNCTION_DEVIATION 0.01 // $11 mm
  #define DEFAULT_ARC_TOLERANCE 0.002 // $12 mm
  #define DEFAULT_REPORT_INCHES 0 // $13
  #define DEFAULT_INVERT_ST_ENABLE 0 // $4
  #define DEFAULT_INVERT_LIMIT_PINS 0 // $5
  #define DEFAULT_SOFT_LIMIT_ENABLE 0 // $20
  #define DEFAULT_HARD_LIMIT_ENABLE 0  // $21
  #define DEFAULT_HOMING_ENABLE 0  // $22 (no switches; $H means "gondola is at home now")
  #define DEFAULT_HOMING_DIR_MASK 0 // $23
  #define DEFAULT_HOMING_FEED_RATE 25.0 // $24
  #define DEFAULT_HOMING_SEEK_RATE 5000.0 // $25
  #define DEFAULT_HOMING_DEBOUNCE_DELAY 250 // $26
  #define DEFAULT_HOMING_PULLOFF 1.0 // $27
  #define DEFAULT_X_OFFSET 300.0 // mm (unused)
  #define DEFAULT_Y_OFFSET 0.0 // mm (unused)
  #define DEFAULT_Z_OFFSET 200.0 // mm (unused)
  #define DEFAULT_DISTANCE 645.0 // $28 pulley centre to pulley centre, mm
  #define DEFAULT_HOMING_VERTICAL_DISTANCE 174.4 // $29 pen tip below the pulley centres at home, mm
  // Gondola and pulley geometry (mm). Changing these needs a new upload.
  // $28 must be the real distance between the two pulley CENTRES.
  // $29 is the height of the PEN TIP below the pulley centres at the home point.
  // POLAR_ATTACH_SPACING_MM: distance between the two belt attachment points on the gondola. 0 = ignore.
  // POLAR_PEN_OFFSET_MM: how far the pen tip hangs below the line between those two points. 0 = ignore.
  // POLAR_PULLEY_RADIUS_MM: pitch radius of the pulleys (20 teeth x 2 mm / 2 / pi = 6.37). 0 = ignore.
  // Assumes the belt runs over the top of each pulley and its loose end hangs on the OUTER side.
  #ifndef POLAR_ATTACH_SPACING_MM
    #define POLAR_ATTACH_SPACING_MM 60.0
  #endif
  #ifndef POLAR_PEN_OFFSET_MM
    #define POLAR_PEN_OFFSET_MM 35.0
  #endif
  #ifndef POLAR_PULLEY_RADIUS_MM
    #define POLAR_PULLEY_RADIUS_MM 6.37
  #endif

  // Drawing area (mm, pen position). Moves outside it are refused with error:33.
  // Set these to the part of the board you really want to use, with a margin from the pulleys and the edges.
  // Set POLAR_AREA_CHECK to 0 to switch the check off.
  #ifndef POLAR_AREA_CHECK
    #define POLAR_AREA_CHECK 1
  #endif
  // X limits follow $28: the area keeps POLAR_AREA_X_MARGIN from each pulley centre, so a new $28 needs no reflash.
  // With $28=645 this gives X 60 to 585, the same as the old fixed values.
  #ifndef POLAR_AREA_X_MARGIN
    #define POLAR_AREA_X_MARGIN 60.0
  #endif
  #define POLAR_AREA_X_MIN (POLAR_AREA_X_MARGIN)
  #define POLAR_AREA_X_MAX (settings.distance - POLAR_AREA_X_MARGIN)
  #ifndef POLAR_AREA_Y_MIN
    #define POLAR_AREA_Y_MIN 80.0
  #endif
  #ifndef POLAR_AREA_Y_MAX
    #define POLAR_AREA_Y_MAX 500.0
  #endif
  // Belt tension limits, as a share of the gondola's weight. Below the minimum a belt is too slack to hold
  // the pen steady (lower outer corners); above the maximum the belts are nearly flat and stretch (top middle).
  // With $28=645 the defaults 0.15 / 2.5 leave out about 5% of the rectangle: below about Y 300 near the side
  // edges (at Y 500 up to X 88 and from X 557) and above Y 94 in the middle. Set POLAR_TENSION_CHECK to 0 to
  // use the plain rectangle again.
  #ifndef POLAR_TENSION_CHECK
    #define POLAR_TENSION_CHECK 1
  #endif
  #ifndef POLAR_MIN_TENSION
    #define POLAR_MIN_TENSION 0.15
  #endif
  #ifndef POLAR_MAX_TENSION
    #define POLAR_MAX_TENSION 2.5
  #endif
  #define POLAR_OUTSIDE_AREA(x,y) (POLAR_AREA_CHECK && system_polar_outside_area((x),(y)))
#endif