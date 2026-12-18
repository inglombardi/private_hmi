/* demo linux for delcom gen2 io chip card 902000
 Wray Hutton 2012
this was compiled and tested on SUSE SLES11 SP2

 a demo program accepts a integer range 0-255 to turn on leds
 retrieves current settings, and then sets new pattern

Requires libhid libusb-compat-0.1.4.tar.bz2
and libusb-1.0.9.tar.bz2   http://www.libusb.org/
to install you will need to .execute configure;make; make install;

you may need to copy cp .h files to usr/include   as they are not installed
#ls /usr/local/lib
libhid.a     libhid.so.0.0.0      libusb-1.0.la        libusb.a   pkgconfig
libhid.la    libusb-0.1.so.4      libusb-1.0.so        libusb.la
libhid.so    libusb-0.1.so.4.4.4  libusb-1.0.so.0      libusb.so
libhid.so.0  libusb-1.0.a         libusb-1.0.so.0.1.0  libyasm.a

you may need to execute the following if it cannot find the library at runtime
#ldconfig -v
to compile
gcc -I/usr/include -o delcomio2 -lhid delcomio2.c
 */
#include <hid.h>
#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>

int main (argc, argv)
    int argc;
    char **argv; {


		int outpattern=0;
		int swstate=0;

		// Set up the libhid interface.
		    HIDInterface* hid;
		    int iface_num = 0;
		    hid_return ret;

		// These are for a delcom gen 2 usb light. YMMV.
		    unsigned short vendor_id  = 0x0fc5;
		    unsigned short product_id = 0xb080;

		if (argc!=2){printf(" Please specify a bit pattern integer 0-255\n");return(0);}


    HIDInterfaceMatcher matcher = { vendor_id, product_id, NULL, NULL, 0 };

    ret = hid_init();
    if (ret != HID_RET_SUCCESS) {
        fprintf(stderr, "hid_init failed with return code %x\n", ret);
        return 1;
    }

    hid = hid_new_HIDInterface();
    if (hid == 0) {
        fprintf(stderr, "hid_new_HIDInterface() failed, out of memory?\n");
        return 1;
    }

    ret = hid_force_open(hid, iface_num, &matcher, 3);
    if (ret != HID_RET_SUCCESS) {
        fprintf(stderr, "hid_force_open failed with return code %d\n", ret);
        return 1;
    }

    // Path to the LEDs
    int path[2];
    path[0] = 0xff000000;
    path[1] = 0x00000000;

    // Set up the packet
    char* buf = malloc(8);
    int i;
    for (i = 0; i < 8; i++) {
        buf[i] = 0;
    }


        // We are reading the feature to find out the current status.
        buf[0] = 100;
        hid_get_feature_report(hid, path, 1, buf, 8);

        if (ret != HID_RET_SUCCESS) {
           fprintf(stderr, "hid_get_feature_report failed()\n");
           return 1;
        }

        printf("READ LED STATE: %2x %d ",buf[2]&0xff,((buf[2]&0xff)^0xff));
				printf("SW STATE: %x %d \n",buf[0]&0xff,((buf[0]&0xff)^0xff));

    // We are doing an 8 byte write feature to set the active LED.
     outpattern=atoi(argv[1]); //^0xff;
   buf[0] = 101;
	 buf[1] = 12;
	 // buf[2] is the LSB, buf[3] is the MSB
	 buf[2] = outpattern;
   buf[3] = 0xFF;


        hid_set_feature_report(hid, path, 1, buf, 8);
        if (ret != HID_RET_SUCCESS) {
           fprintf(stderr, "hid_set_feature_report failed()\n");
           return 1;
        }


}
