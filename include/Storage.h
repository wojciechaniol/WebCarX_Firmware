/*
   Keeps a copy of the active profile's settings in NVS (flash), so the car
   remembers them after a restart without waiting for the phone.

     - load(): in setup(), BEFORE the tasks start (nobody else runs yet).
       Reads the saved Settings and puts them into Shared::setSettings().
     - update(): PERIPH task. Saves once the settings stopped changing for
       NVS_SAVE_DELAY_MS - clicking through colours = one flash write, not ten.
*/
#pragma once

namespace Storage {
  void load();
  void update();
}
