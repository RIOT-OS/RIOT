ifneq (,$(filter stdio_default,$(USEMODULE)))
  # None of the currently (Jan 2027) supported emulators emulates USB
  ifeq (1,$(EMULATE))
    ifeq (,$(filter stdio_uart,$(USEMODULE)))
      USEMODULE += stdio_uart
      $(call echowarn,("USB is not emulated, using stdio_uart"\
                       "instead of stdio_cdc_acm."))
      # The module selection is not tracked: running without building reuses
      # whatever ELF file was built last
      ifeq (,$(filter all flash link,$(or $(MAKECMDGOALS),all)))
        ifneq (,$(filter term cleanterm test test-% debug debug-% emulate,\
                         $(MAKECMDGOALS)))
          $(call echoerr,("Not rebuilding: a firmware built without"\
                          "EMULATE=1 still uses stdio_cdc_acm and prints"\
                          "nothing. Add \"all\" to the make goals."))
        endif
      endif
    endif
  else ifneq (,$(filter tinyusb_device,$(USEMODULE))$(filter tinyusb,$(USEPKG)))
    # Use stdio_tinyusb_cdc_acm only if no other stdio is requested explicitly
    # and tinyusb_device is used for any other reason
    USEMODULE += stdio_tinyusb_cdc_acm
  else
    # Use stdio_cdc_acm only if no other stdio is requested explicitly.
    USEMODULE += stdio_cdc_acm
  endif
  FEATURES_REQUIRED += highlevel_stdio

  # Enforce tests to wait a bit for the serial port after reset
  TERM_DELAY ?= 2
  TESTRUNNER_CONNECT_DELAY ?= $(TERM_DELAY)
  $(call target-export-variables,test,TESTRUNNER_CONNECT_DELAY)
endif
