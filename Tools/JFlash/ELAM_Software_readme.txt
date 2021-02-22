ELAM software release has 4 files.
ELAM_Software_readme.txt: This file. 
ELAM_app_x_xx_CRC.srec: This file is used to flash over over can, 
and is sent to the customer, or used on already potted bases.
ELAMX_XX.srec: This file includes the bootloader and the application,
it is used to flash unpotted units with a J-link or J-flasher
elamX_XX.jflash: This is a Project file used by segger J-Flash to load the SREC file onto the Segger ARM Flasher.
This is used by production. The project has a property to "bind" it to a flasher via Serial number.
This serial may need to be changed to whichever flasher is needing updating