/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: weather.c
 *  Usage: functions handling time and the weather
 *
 * Originally from CircleMUD 3.0 bpl 11.
 * All rights reserved.  See license.doc for complete information.
 * Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University
 * CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.
 * -------------------------------------------------------------------------- */

#include "common.h"
#include "room.h"
#include "weather.h"

/* Functions ________________________________________________________________ */
void weather_and_time(int mode)
{
  another_hour(mode);
  if (mode)
    weather_change();
}

void another_hour(int mode)
{
  mud.time.hours++;

  if (mode) {
    switch (mud.time.hours) {
    case 5:
      mud.weather.sunlight = SUN_RISE;
      send_to_outdoor("O Sol fulge seus raios ao Leste.\r\n");
      break;
    case 6:
      mud.weather.sunlight = SUN_LIGHT;
      send_to_outdoor("Mais um grande dia se iniciou.\r\n");
      break;
    case 21:
      mud.weather.sunlight = SUN_SET;
      send_to_outdoor("O Sol vagarosamente se põe ao Oeste.\r\n");
      break;
    case 22:
      mud.weather.sunlight = SUN_DARK;
      send_to_outdoor("Tenebrosamente, cai a noite.\r\n");
      break;
    default:
      break;
    }
  }
  if (mud.time.hours > 23) {	/* Changed by HHS due to bug ??? */
    mud.time.hours -= 24;
    mud.time.day++;

    if (mud.time.day > 34) {
      mud.time.day = 0;
      mud.time.month++;

      if (mud.time.month > 16) {
	mud.time.month = 0;
	mud.time.year++;
      }
    }
  }
}

void weather_change(void)
{
  int diff, change;
  if ((mud.time.month >= 9) && (mud.time.month <= 16))
    diff = (mud.weather.pressure > 985 ? -2 : 2);
  else
    diff = (mud.weather.pressure > 1015 ? -2 : 2);

  mud.weather.change += (dice(1, 4) * diff + dice(2, 6) - dice(2, 6));

  mud.weather.change = MIN(mud.weather.change, 12);
  mud.weather.change = MAX(mud.weather.change, -12);

  mud.weather.pressure += mud.weather.change;

  mud.weather.pressure = MIN(mud.weather.pressure, 1040);
  mud.weather.pressure = MAX(mud.weather.pressure, 960);

  change = 0;

  switch (mud.weather.sky) {
  case SKY_CLOUDLESS:
    if (mud.weather.pressure < 990)
      change = 1;
    else if (mud.weather.pressure < 1010)
      if (dice(1, 4) == 1)
	change = 1;
    break;
  case SKY_CLOUDY:
    if (mud.weather.pressure < 970)
      change = 2;
    else if (mud.weather.pressure < 990) {
      if (dice(1, 4) == 1)
	change = 2;
      else
	change = 0;
    } else if (mud.weather.pressure > 1030)
      if (dice(1, 4) == 1)
	change = 3;

    break;
  case SKY_RAINING:
    if (mud.weather.pressure < 970) {
      if (dice(1, 4) == 1)
	change = 4;
      else
	change = 0;
    } else if (mud.weather.pressure > 1030)
      change = 5;
    else if (mud.weather.pressure > 1010)
      if (dice(1, 4) == 1)
	change = 5;

    break;
  case SKY_LIGHTNING:
    if (mud.weather.pressure > 1010)
      change = 6;
    else if (mud.weather.pressure > 990)
      if (dice(1, 4) == 1)
	change = 6;

    break;
  default:
    change = 0;
    mud.weather.sky = SKY_CLOUDLESS;
    break;
  }

  switch (change) {
    case 0:
      break;
    case 1:
      send_to_outdoor("Nuvens misteriosas aparecem no céu.\r\n");
      mud.weather.sky = SKY_CLOUDY;
      break;
    case 2:
      send_to_outdoor("A chuva começa a cair.\r\n");
      mud.weather.sky = SKY_RAINING;
      break;
    case 3:
      send_to_outdoor("As nuvens desapareceram do céu.\r\n");
      mud.weather.sky = SKY_CLOUDLESS;
      break;
    case 4:
      send_to_outdoor("O céu volta a ser luminoso.\r\n");
      mud.weather.sky = SKY_LIGHTNING;
      break;
    case 5:
      send_to_outdoor("A chuva parou.\r\n");
      mud.weather.sky = SKY_CLOUDY;
      break;
    case 6:
      send_to_outdoor("A luminosidade do céu desapareceu.\r\n");
      mud.weather.sky = SKY_RAINING;
      break;
    default:
      break;
  }
}
