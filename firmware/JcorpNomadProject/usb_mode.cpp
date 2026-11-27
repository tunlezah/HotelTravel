// usb_mode.cpp
#include "boot_mode.h"      // for set_boot_mode()/MEDIA_MODE
#include <USB.h>
#include <USBMSC.h>
#include "NomadSD.h"
#include "NomadBrand.h"   // NOMAD_APP_NAME: what a computer shows for the device
#define BOOT_BUTTON_PIN 0

// The name a computer shows for the USB device (lsusb, System Information, the router's USB
// list) comes from USB_MANUFACTURER and USB_PRODUCT in build_opt.h, not from here: with
// CDC-on-boot the core starts USB in app_main(), before any of our code runs, and the names
// can't change after that. Keep them the same as NOMAD_APP_NAME; this stops a build where
// they differ (an IDE or ESP-IDF build without build_opt.h has neither, and isn't checked).
#if defined(USB_PRODUCT) && defined(USB_MANUFACTURER)
static constexpr bool nomadSameText(const char *a, const char *b) {
  return *a == *b && (*a == '\0' || nomadSameText(a + 1, b + 1));
}
static_assert(nomadSameText(USB_PRODUCT, NOMAD_APP_NAME) && nomadSameText(USB_MANUFACTURER, NOMAD_APP_NAME),
              "build_opt.h's USB_PRODUCT and USB_MANUFACTURER must be NOMAD_APP_NAME (NomadBrand.h)");
#endif

// TinyUSB soft connect/disconnect (compiled into the prebuilt core lib).
// Used to re-enumerate once the disk is actually ready, see usb_setup().
extern "C" {
  bool tud_disconnect(void);
  bool tud_connect(void);
}

// USB Mass Storage Class (MSC) object
USBMSC msc;

// SDMMC pin configuration
int clk = 14;
int cmd = 15;
int d0  = 16;
int d1  = 18;
int d2  = 17;
int d3  = 21;
bool onebit = false; // using full 4-bit wiring

// true once the host writes a sector this session. on exit it tells us the card
// changed and needs a rescan (read-only browsing doesnt)
static volatile bool s_usbWroteData = false;

// Callbacks.
// The host moves data in chunks of CFG_TUD_MSC_BUFSIZE (4KB = 8 sectors). Each chunk
// is one multi-sector SD command. 8 single-sector commands would spend more time on
// command overhead than on data.

static int32_t onWrite(uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t bufsize) {
  uint32_t secSize = NomadSD.sectorSize();
  if (!secSize || offset != 0 || (bufsize % secSize) != 0) {
    return -1;  // disk error / partial-sector op we don't support
  }
  s_usbWroteData = true;
  if (!NomadSD.writeRAWMulti(buffer, lba, bufsize / secSize)) {
    return -1;
  }
  return bufsize;
}

static int32_t onRead(uint32_t lba, uint32_t offset, void *buffer, uint32_t bufsize) {
  uint32_t secSize = NomadSD.sectorSize();
  if (!secSize || offset != 0 || (bufsize % secSize) != 0) {
    return -1;
  }
  if (!NomadSD.readRAWMulti((uint8_t *)buffer, lba, bufsize / secSize)) {
    return -1;
  }
  return bufsize;
}

static bool onStartStop(uint8_t power_condition, bool start, bool load_eject) {
  log_i("Start/Stop power: %u\tstart: %d\teject: %d",
        power_condition, start, load_eject);
  return true;
}

static void usbEventCallback(void*, esp_event_base_t event_base,
                             int32_t event_id, void*) {
  if (event_base == ARDUINO_USB_EVENTS) {
    switch (event_id) {
      case ARDUINO_USB_STOPPED_EVENT:
        // Host ejected the drive > switch back to Media on next boot
        if (s_usbWroteData) {
          set_needs_reindex_flag();
        }
        set_boot_mode(MEDIA_MODE);
        esp_restart();
        break;
      default:
        break;
    }
  }
}

// USB mode entry points

void usb_setup() {
  Serial.println(">>> USB mode: mounting SD & starting MSC");

  NomadSD.setPins(clk, cmd, d0, d1, d2, d3);
  // raw card init only: MSC shuttles sectors and the host interprets the filesystem, so
  // USB mode works whatever format the card holds, and can never trigger a
  // mount-failure auto-format like SD_MMC could
  if (!NomadSD.beginRaw(false, SDMMC_FREQ_HIGHSPEED)) {
    Serial.println("ERROR: SD card init failed!");
    return;
  }

  // Configure MSC. The SCSI names are what Windows calls the drive ("Travel Media Card USB
  // Device"): vendor up to 8 bytes, product up to 16. The name the drive shows in Explorer or
  // Finder is the card's own volume label, which the card tools set (format_card.py).
  msc.vendorID(NOMAD_APP_NAME);
  msc.productID("Media Card");
  msc.productRevision("1.0");
  msc.onRead(onRead);
  msc.onWrite(onWrite);
  msc.onStartStop(onStartStop);
  msc.mediaPresent(true);
  msc.begin(NomadSD.numSectors(), NomadSD.sectorSize());

  USB.begin();
  USB.onEvent(usbEventCallback);

  // With CDC-on-boot the USB stack enumerates before setup() runs, when this LUN has no
  // media, geometry or callbacks yet. The host sees an empty card reader and takes its
  // time re-polling, so drop off the bus and come back now that the disk is real.
  tud_disconnect();
  delay(150);
  tud_connect();

  Serial.println("USB Mass Storage ready, waiting for the host.");
}

void usb_loop() {
  delay(25);  // feed WDT; button poll needs no more than this

  // Store "the computer changed the card" as soon as it happens. Pulling the stick out of
  // the computer is a power cut: neither the eject event nor the button below gets to run.
  static bool flagStored = false;
  if (s_usbWroteData && !flagStored) {
    set_needs_reindex_flag();
    flagStored = true;
  }

  if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
    if (s_usbWroteData) {
      set_needs_reindex_flag();
    }
    set_boot_mode(MEDIA_MODE);
    esp_restart();
  }
}
