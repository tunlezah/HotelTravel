// NomadBrand.h - the product's names, the one place the firmware keeps them.
//
// NOMAD_APP_NAME is what people see: the hotspot's default name, the name TVs list (DLNA) and
// its maker, the OPDS catalogue reading apps show, the pages the firmware builds (/setup, the
// busy page, a turned-off section), the messages the admin panel shows, and what a computer
// shows for the device in USB mode. The web interface on the card has its own copy,
// NOMAD_BRAND in SD_Card_Template/theme-boot.js: change both together.
//
// Plain C, so the screen's C files and the host tests can use it too. Keep it to letters,
// digits, spaces and simple punctuation (no < > & " or %): it goes into XML, HTML, JSON and log
// formats as it is. It is also the hotspot's default name, so 1 to 32 bytes, and USB mode's
// SCSI vendor name, which shows the first 8 bytes.
//
// Internal names stay as they are (file names, Nomad* sources, NOMAD_* macros, nomad_* keys):
// people don't see them, and renaming them would break upgrades and upstream merges.
#ifndef NOMAD_BRAND_H
#define NOMAD_BRAND_H

#ifndef NOMAD_APP_NAME
#define NOMAD_APP_NAME "Travel"
#endif

// NOMAD_HOST_NAME is the name on the network: <name>.local over mDNS, <name>.lan from the
// hotspot's DNS, the name routers list the device under, and the only names its web server
// and DNS answer to besides its address (kNomadOwnNames in NomadNetGuard.h). It is not
// NOMAD_APP_NAME: "travel" is an internet top-level domain (.travel, and .travelers), so a
// name like www.travel belongs to someone else, who could point it at this device's address
// and read it as that name (DNS rebinding). The host name must not be a delegated TLD: check
// https://data.iana.org/TLD/tlds-alpha-by-domain.txt ("traveller" is not one, 2026-11-26).
// Lower-case letters, digits and hyphens, at most 32 bytes. The web interface has its own
// copy, NOMAD_BRAND.host in SD_Card_Template/theme-boot.js.
#ifndef NOMAD_HOST_NAME
#define NOMAD_HOST_NAME "traveller"
#endif

#endif  // NOMAD_BRAND_H
