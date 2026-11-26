// NomadBrand.h - the product's name, the one place the firmware keeps it.
//
// It is what people see: the hotspot's default name, the name TVs list (DLNA) and its maker,
// the OPDS catalogue reading apps show, the pages the firmware builds (/setup, the busy page,
// a turned-off section) and the messages the admin panel shows. The web interface on the card
// has its own copy, NOMAD_BRAND in SD_Card_Template/theme-boot.js: change both together.
//
// Plain C, so the screen's C files can use it too. Keep it to letters, digits, spaces and
// simple punctuation (no < > & " or %): it goes into XML, HTML, JSON and log formats as it is.
// It is also the hotspot's default name, so 1 to 32 bytes.
//
// Internal names stay as they are (file names, Nomad* sources, NOMAD_* macros, nomad_* keys):
// people don't see them, and renaming them would break upgrades and upstream merges.
#ifndef NOMAD_BRAND_H
#define NOMAD_BRAND_H

#ifndef NOMAD_APP_NAME
#define NOMAD_APP_NAME "Nomad"
#endif

#endif  // NOMAD_BRAND_H
